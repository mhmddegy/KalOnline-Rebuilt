# Quest currency reward persistence

For the exercised quest15020 completion, rebuilt Main and Data persist a three-unit Money31 reward as either a newly created wallet or an increment from five to eight in an existing wallet. The completed quest and wallet survive cold reload; the synthetic foreign owner and item remain unchanged. Both Main and Data Debug/Release combinations pass for each profile using a dedicated Auth fixture and disposable SQL.

The verification is limited to these bounded rebuilt cases. It is separate from matching-original Main observations using scripted peers and does not establish matching-original SQL or all currency behavior. [Receipts, fingerprints and fixture scope](../reverse/quest-currency-composed-sql/README.md).
