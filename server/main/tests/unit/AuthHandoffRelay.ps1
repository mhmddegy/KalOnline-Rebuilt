if (!('MainSvrTTest.AuthHandoffRelay' -as [type])) {
    Add-Type -TypeDefinition @'
using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Net;
using System.Net.Sockets;
using System.Threading;
using System.Threading.Tasks;

namespace MainSvrTTest
{
    public sealed class AuthHandoffRelay : IDisposable
    {
        private const uint InitialAccount = 1234;
        private const byte ServerId = 1;
        private const int HeaderSize = 3;
        private const int FrameCapacity = 8000;
        private static readonly byte[] Registration = { 6, 0, 8, ServerId, 0, 18 };
        private static readonly byte[] CloseFrame = { 3, 0, 4 };

        private readonly int authPort;
        private readonly byte initialLogoutReason;
        private readonly TcpListener listener = new TcpListener(IPAddress.Loopback, 0);
        private readonly CancellationTokenSource lifetime = new CancellationTokenSource();
        private readonly EventWaitHandle ready;
        private readonly EventWaitHandle dropped;
        private readonly EventWaitHandle restored;
        private readonly Task completion;
        private int disposed;

        public int Port { get; }

        public AuthHandoffRelay(int authPort, string eventPrefix, byte initialLogoutReason)
        {
            if (authPort < 1 || authPort > 65535) throw new ArgumentOutOfRangeException(nameof(authPort));
            if (string.IsNullOrWhiteSpace(eventPrefix)) throw new ArgumentException("Missing relay event prefix.", nameof(eventPrefix));
            this.authPort = authPort;
            this.initialLogoutReason = initialLogoutReason;
            try
            {
                ready = CreateEvent(eventPrefix + "-Ready");
                dropped = CreateEvent(eventPrefix + "-Dropped");
                restored = CreateEvent(eventPrefix + "-Restored");
                listener.Server.ExclusiveAddressUse = true;
                listener.Start(1);
                Port = ((IPEndPoint)listener.LocalEndpoint).Port;
                lifetime.CancelAfter(TimeSpan.FromSeconds(55));
                completion = RunAsync(lifetime.Token);
            }
            catch
            {
                listener.Stop();
                ReleaseEvents();
                throw;
            }
        }

        private static EventWaitHandle CreateEvent(string name)
        {
            bool created;
            var handle = new EventWaitHandle(false, EventResetMode.ManualReset, name, out created);
            if (created) return handle;
            handle.Dispose();
            throw new InvalidOperationException("The Auth relay event prefix is already in use.");
        }

        public void AssertCompleted()
        {
            completion.WaitAsync(TimeSpan.FromSeconds(8)).GetAwaiter().GetResult();
        }

        public void Dispose()
        {
            if (Interlocked.Exchange(ref disposed, 1) != 0) return;
            lifetime.Cancel();
            listener.Stop();
            completion.ContinueWith(task =>
            {
                if (task.IsFaulted) _ = task.Exception;
                ReleaseEvents();
            }, CancellationToken.None, TaskContinuationOptions.ExecuteSynchronously, TaskScheduler.Default);
        }

        private void ReleaseEvents()
        {
            restored?.Dispose();
            dropped?.Dispose();
            ready?.Dispose();
            lifetime.Dispose();
        }

        private async Task RunAsync(CancellationToken stop)
        {
            var session = await DropInitialConnectionAsync(stop);
            dropped.Set();

            using var handoff = CancellationTokenSource.CreateLinkedTokenSource(stop);
            handoff.CancelAfter(TimeSpan.FromSeconds(18));
            using var main = await listener.AcceptTcpClientAsync(handoff.Token);
            using var auth = await ConnectAuthAsync(handoff.Token);
            var fromMain = main.GetStream();
            var fromAuth = auth.GetStream();
            var inbound = ForwardAsync(fromAuth, fromMain, handoff.Token);
            try
            {
                await ValidateAndForwardAsync(fromMain, fromAuth, Registration, "server registration", handoff.Token);
                await ValidateAndForwardAsync(fromMain, fromAuth, session.ReloginFrame(), "original account relogin", handoff.Token);
                using var observer = await ConnectAuthAsync(handoff.Token);
                var observation = observer.GetStream();
                var version = await ReadFrameAsync(observation, handoff.Token);
                Require(version != null && version[2] == 0, "Auth observer did not receive its version greeting.");
                await RequireUserCountAsync(observation, 1, handoff.Token);

                handoff.CancelAfter(TimeSpan.FromSeconds(12));
                restored.Set();
                await ForwardThroughCloseAsync(fromMain, fromAuth, observation, session, initialLogoutReason, handoff.Token);
                try { await inbound; }
                catch (IOException error) when (error.InnerException is SocketException socketError &&
                    socketError.SocketErrorCode == SocketError.ConnectionReset)
                {
                    // The validated close frame can end the Auth transport with a reset.
                }
            }
            finally
            {
                handoff.Cancel();
                await RetireAsync(inbound);
            }
        }

        private async Task<Session> DropInitialConnectionAsync(CancellationToken stop)
        {
            using var main = await listener.AcceptTcpClientAsync(stop);
            using var auth = await ConnectAuthAsync(stop);
            using var bridge = CancellationTokenSource.CreateLinkedTokenSource(stop);
            var fromMain = main.GetStream();
            var fromAuth = auth.GetStream();
            var capture = new LoginCapture();
            var outbound = ForwardAsync(fromMain, fromAuth, bridge.Token, capture.Request);
            var inbound = ForwardAsync(fromAuth, fromMain, bridge.Token, capture.Reply);
            var readySignal = Task.Run(() => WaitHandle.WaitAny(
                new[] { ready, bridge.Token.WaitHandle }, TimeSpan.FromSeconds(15)));
            try
            {
                var first = await Task.WhenAny(readySignal, outbound, inbound);
                await first;
                Require(first == readySignal && await readySignal == 0,
                    "The entered client did not signal readiness before Auth disconnected.");
                return capture.InitialSession();
            }
            finally
            {
                bridge.Cancel();
                main.Dispose();
                auth.Dispose();
                await readySignal;
                await RetireAsync(Task.WhenAll(outbound, inbound));
            }
        }

        private async Task<TcpClient> ConnectAuthAsync(CancellationToken stop)
        {
            var client = new TcpClient(AddressFamily.InterNetwork);
            try
            {
                await client.ConnectAsync(IPAddress.Loopback, authPort, stop);
                return client;
            }
            catch
            {
                client.Dispose();
                throw;
            }
        }

        private static async Task ForwardThroughCloseAsync(NetworkStream fromMain, NetworkStream fromAuth,
            NetworkStream observer, Session session, byte logoutReason, CancellationToken stop)
        {
            bool verifiedLogout = false;
            while (true)
            {
                var frame = await ReadFrameAsync(fromMain, stop);
                Require(frame != null, "Main disconnected before its Auth close frame.");
                if (frame[2] == 4)
                {
                    Require(frame.AsSpan().SequenceEqual(CloseFrame) && verifiedLogout,
                        "Main sent an unexpected Auth close frame or skipped the original account logout.");
                    await WriteFrameAsync(fromAuth, frame, stop);
                    return;
                }

                await WriteFrameAsync(fromAuth, frame, stop);
                if (frame[2] == 2 && frame.Length >= 11 && ReadDword(frame, 7) == InitialAccount)
                {
                    Require(!verifiedLogout && session.MatchesLogout(frame, logoutReason),
                        "Main did not log out the original retained Auth session exactly once.");
                    // Leave later login frames queued on Main's side until Auth has removed this owner.
                    await RequireUserCountAsync(observer, 0, stop);
                    verifiedLogout = true;
                }
            }
        }

        private static async Task RequireUserCountAsync(NetworkStream observer, ushort expected, CancellationToken stop)
        {
            using var poll = CancellationTokenSource.CreateLinkedTokenSource(stop);
            poll.CancelAfter(TimeSpan.FromSeconds(3));
            var request = new byte[] { 8, 0, 5, 0x41, 0x75, 0x74, 0x68, ServerId };
            try
            {
                while (true)
                {
                    await WriteFrameAsync(observer, request, poll.Token);
                    var reply = await ReadFrameAsync(observer, poll.Token);
                    Require(reply != null && reply.Length == 12 && reply[2] == 2 &&
                        ReadDword(reply, 3) == ReadDword(request, 3) && reply[7] == ServerId,
                        "Auth observer received an unexpected user-count reply.");
                    if (BinaryPrimitives.ReadUInt16LittleEndian(reply.AsSpan(8)) == expected) return;
                    await Task.Delay(40, poll.Token);
                }
            }
            catch (OperationCanceledException) when (!stop.IsCancellationRequested)
            {
                throw new TimeoutException("Auth did not report the expected active-user count of " + expected + ".");
            }
        }

        private static async Task ValidateAndForwardAsync(NetworkStream source, NetworkStream destination,
            byte[] expected, string name, CancellationToken stop)
        {
            var frame = await ReadFrameAsync(source, stop);
            Require(frame != null && frame.AsSpan().SequenceEqual(expected), "Unexpected Auth " + name + " frame.");
            await WriteFrameAsync(destination, frame, stop);
        }

        private static async Task ForwardAsync(NetworkStream source, NetworkStream destination,
            CancellationToken stop, Action<byte[]> observe = null)
        {
            byte[] frame;
            while ((frame = await ReadFrameAsync(source, stop)) != null)
            {
                observe?.Invoke(frame);
                await WriteFrameAsync(destination, frame, stop);
            }
        }

        private static async Task<byte[]> ReadFrameAsync(NetworkStream source, CancellationToken stop)
        {
            var header = new byte[2];
            if (!await FillAsync(source, header, 0, stop)) return null;
            var size = BinaryPrimitives.ReadUInt16LittleEndian(header);
            Require(size >= HeaderSize && size <= FrameCapacity, "Invalid Auth fixture frame length.");
            var frame = new byte[size];
            header.CopyTo(frame, 0);
            if (!await FillAsync(source, frame, header.Length, stop))
                throw new EndOfStreamException("Auth fixture disconnected within a frame.");
            return frame;
        }

        private static async Task<bool> FillAsync(NetworkStream source, byte[] bytes, int offset, CancellationToken stop)
        {
            var end = offset;
            while (end < bytes.Length)
            {
                var count = await source.ReadAsync(bytes, end, bytes.Length - end, stop);
                if (count == 0)
                {
                    if (end == offset) return false;
                    throw new EndOfStreamException("Auth fixture disconnected within a frame.");
                }
                end += count;
            }
            return true;
        }

        private static Task WriteFrameAsync(NetworkStream destination, byte[] frame, CancellationToken stop)
        {
            return destination.WriteAsync(frame, 0, frame.Length, stop);
        }

        private static async Task RetireAsync(Task pending)
        {
            try { await pending; }
            catch (OperationCanceledException) { }
            catch (ObjectDisposedException) { }
            catch (IOException) { }
        }

        private static uint ReadDword(byte[] frame, int offset)
        {
            return BinaryPrimitives.ReadUInt32LittleEndian(frame.AsSpan(offset));
        }

        private static void Require(bool condition, string message)
        {
            if (!condition) throw new InvalidOperationException(message);
        }

        private sealed class LoginCapture
        {
            private readonly Dictionary<uint, byte[]> requests = new Dictionary<uint, byte[]>();
            private Session initial;

            public void Request(byte[] frame)
            {
                if (frame[2] != 1 || frame.Length < 15) return;
                var endpoint = new byte[6];
                Buffer.BlockCopy(frame, frame.Length - endpoint.Length, endpoint, 0, endpoint.Length);
                lock (requests) requests[ReadDword(frame, 3)] = endpoint;
            }

            public void Reply(byte[] frame)
            {
                if (frame[2] != 1 || frame.Length < 21) return;
                var id = ReadDword(frame, 3);
                lock (requests)
                {
                    byte[] endpoint;
                    if (!requests.Remove(id, out endpoint)) return;
                    if (initial == null && frame[11] == 1 && ReadDword(frame, 7) == InitialAccount)
                        initial = new Session(id, endpoint);
                }
            }

            public Session InitialSession()
            {
                lock (requests)
                {
                    Require(initial != null, "The Auth relay did not observe the initial admitted account.");
                    return initial;
                }
            }
        }

        private sealed class Session
        {
            private readonly uint id;
            private readonly byte[] endpoint;

            public Session(uint id, byte[] endpoint)
            {
                this.id = id;
                this.endpoint = endpoint;
            }

            public byte[] ReloginFrame()
            {
                var frame = new byte[26];
                frame[0] = (byte)frame.Length;
                frame[2] = 3;
                BinaryPrimitives.WriteUInt32LittleEndian(frame.AsSpan(3), id);
                BinaryPrimitives.WriteUInt32LittleEndian(frame.AsSpan(7), InitialAccount);
                endpoint.CopyTo(frame, 11);
                return frame;
            }

            public bool MatchesLogout(byte[] frame, byte reason)
            {
                return frame.Length == 31 && ReadDword(frame, 3) == id &&
                    frame.AsSpan(11, endpoint.Length).SequenceEqual(endpoint) && frame[30] == reason;
            }
        }
    }
}
'@
}
