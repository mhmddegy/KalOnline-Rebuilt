// ------------------------------------------------------
// Shared memory functions
// Sample file to creat a Shared Memory area...
// Author: Marcio Serolli Pinho
// ------------------------------------------------------

//#include <stdafx.h>
#include "stdafx.h"
#include <windows.h>
#include <stdio.h>
#include <conio.h>


#include "SharedMemoryLib.h"

HANDLE hFileForSeed;
LPINT hViewForSeed, auxForSeed;     

//--------------------------------------------------------
//
//
//
//--------------------------------------------------------
void CreateSharedMemoryArea()
{

	hFileForSeed = CreateFileMapping(INVALID_HANDLE_VALUE, 
		NULL,
		PAGE_READWRITE, 
		0, 
		1024 * 4, 
		"ALongFileName");
	if (hFileForSeed == NULL)
	{
//		 printf("SHARE MEMORY LIB: Unable to create a file.");
//		 exit(1);
		return;
	}

	hViewForSeed = (LPINT) MapViewOfFile(hFileForSeed, 
		FILE_MAP_ALL_ACCESS,  
		0,
		0,
		0);
	if (hViewForSeed == NULL)
	{
//		 printf("Unable to create a VIEW.");
//		 exit(1);
		return;
	}
//	printf("SHARE MEMORY LIB: Shared memory has been successfully created....\n");

	auxForSeed = hViewForSeed;

}    
//--------------------------------------------------------
//
//
//
//--------------------------------------------------------
void OpenSharedMemory()
{
   hFileForSeed = OpenFileMapping(FILE_MAP_ALL_ACCESS, 
		FALSE,
		"ALongFileName");            
	if (hFileForSeed == NULL)
	{
//		 printf("SHARE MEMORY LIB: Unable to open the shared area.\n");
//		 exit(1);
		return;
	}

	hViewForSeed = (LPINT) MapViewOfFile(hFileForSeed, 
		FILE_MAP_ALL_ACCESS, //FILE_MAP_WRITE | FILE_MAP_READ, 
		0,
		0,
		0);
	if (hViewForSeed == NULL)
	{
//		 printf("SHARE MEMORY LIB: Unable to create a VIEW.\n");
//		 exit(1);
		return;
	}
//	printf("SHARE MEMORY LIB: Shared memory has been successfully openned....\n");

	auxForSeed = hViewForSeed;
}
//--------------------------------------------------------
//
//
//
//--------------------------------------------------------
void DestroySharedMemoryArea ()
{
	if ( NULL == hFileForSeed ) return ;

	if (!UnmapViewOfFile(hViewForSeed)) 
	{ 
 //      printf("Could not unmap view of file."); 
	} 
	
	CloseHandle(hFileForSeed); 
    
//	printf("SHARE MEMORY LIB: Shared memory has been successfully destroyed....\n");

//	printf("The end.\n");
}
//--------------------------------------------------------
//
//
//
//--------------------------------------------------------
void WriteOnSharedMemory(DWORD data, int position)
{
//	printf("Writing data on the shared area...\n");
	if ( NULL != hFileForSeed )
		auxForSeed[position] = data;
}

//--------------------------------------------------------
//
//
//
//--------------------------------------------------------
void ReadFromSharedMemory(DWORD *data, int position)
{
//	printf("Reading data on the shared area...\n");
	if ( NULL != hFileForSeed )
		*data = auxForSeed[position];
}
