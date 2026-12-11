// ------------------------------------------------------
// SharedMemoryLib.h
// Shared memory functions HEADERS
// ------------------------------------------------------

void CreateSharedMemoryArea(void);
void OpenSharedMemory(void);
void DestroySharedMemoryArea (void);
void WriteOnSharedMemory(DWORD data, int position);
void ReadFromSharedMemory(DWORD *data, int position);



typedef struct  {
	DWORD nSeed[4];
} SeedValue ;


