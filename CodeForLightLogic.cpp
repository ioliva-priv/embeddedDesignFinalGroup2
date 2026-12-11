#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <iostream>
#include <math.h>
#include <algorithm>
#include <iterator>

using namespace std;

// Physical base address of FPGA Devices 
const unsigned int LW_BRIDGE_BASE 	= 0xFF200000;  // Base offset 

// Length of memory-mapped IO window 
const unsigned int LW_BRIDGE_SPAN 	= 0x00020000;  // Address map size

// Cyclone V FPGA device addresses
const unsigned int ADC_BASE		= 0x00000080;  // ADC offset
const unsigned int angle_out	= 0x00000070;	// PIO to output angle to FPGA
const unsigned int LEDR_BASE 	= 0x00000000;  // Leds offset 
const unsigned int SW_BASE 		= 0x00000040;  // Switches offset
const unsigned int KEY_BASE 	= 0x00000050;  // Push buttons offset

/** 
 * Write a 4-byte value at the specified general-purpose I/O location. 
 * 
 * @param pBase	Base address returned by 'mmap'. 
 * @parem offset	Offset where device is mapped. 
 * @param value	Value to be written. 
 */ 
void RegisterWrite(char *pBase, unsigned int reg_offset, int value) 
{ 
	* (volatile unsigned int *)(pBase + reg_offset) = value; 
} 

/** 
 * Read a 4-byte value from the specified general-purpose I/O location. 
 * 
 * @param pBase	Base address returned by 'mmap'. 
 * @param offset	Offset where device is mapped. 
 * @return		Value read. 
 */ 
int RegisterRead(char *pBase, unsigned int reg_offset) 
{ 
	return * (volatile unsigned int *)(pBase + reg_offset); 
} 

/** 
 * Initialize general-purpose I/O 
 *  - Opens access to physical memory /dev/mem 
 *  - Maps memory into virtual address space 
 * 
 * @param fd	File descriptor passed by reference, where the result 
 *			of function 'open' will be stored. 
 * @return	Address to virtual memory which is mapped to physical, 
 *          	or MAP_FAILED on error. 
 */ 
char *Initialize(int *fd) 
{
	// Open /dev/mem to give access to physical addresses
	*fd = open( "/dev/mem", (O_RDWR | O_SYNC));
	if (*fd == -1)			//  check for errors in openning /dev/mem
	{
        cout << "ERROR: could not open /dev/mem..." << endl;
        exit(1);
	}
	
   // Get a mapping from physical addresses to virtual addresses
   char *virtual_base = (char *)mmap (NULL, LW_BRIDGE_SPAN, (PROT_READ | PROT_WRITE), MAP_SHARED, *fd, LW_BRIDGE_BASE);
   if (virtual_base == MAP_FAILED)		// check for errors
   {
      cout << "ERROR: mmap() failed..." << endl;
      close (*fd);		// close memory before exiting
      exit(1);        // Returns 1 to the operating system;
   }
   return virtual_base;
}

/** 
 * Close general-purpose I/O. 
 * 
 * @param pBase	Virtual address where I/O was mapped. 
 * @param fd	File descriptor previously returned by 'open'. 
 */ 
void Finalize(char *pBase, int fd) 
{
	if (munmap (pBase, LW_BRIDGE_SPAN) != 0)
	{
      cout << "ERROR: munmap() failed..." << endl;
      exit(1);
	}
   close (fd); 	// close memory
}


int* Calibration()
{
	int fd; 
	int* analog = new int[4];
	int y;

	char *pBase = Initialize(&fd); 
	for(int i=0;i<3;i++)
	{
	
	cout << "Press y to Give" << i << "photo resistor max light " << endl;
	cin >> y; 
	// Enable continuous updating
	while(analog[i] < 2000)
	{
	usleep(10000);
	analog[i] = RegisterRead(pBase, ADC_BASE+i) & 0x0FFF;
	}
	cout << analog[i]; 
	}
return analog; 
// Done 
	Finalize(pBase, fd); 
delete[] analog; 
}
int* GetValues()
{
	int fd; 
	int* analog = new int[4];

	char *pBase = Initialize(&fd); 
	for(int i=0;i<3;i++)
	{
	analog[i] = RegisterRead(pBase, ADC_BASE+i) & 0x0FFF;
	cout<< analog[i];
	}
	return analog; 
	Finalize(pBase, fd); 
delete[] analog; 
}

int main() 
{
float TempMax =0;; 
int* MaxVal = Calibration();
int* Values = GetValues(); 
float TempArray[4]; 
int spideron = 0; 
cout << "do you wanna activate the spider (1 for yes, 0 for no)" <<endl; 
cin >> spideron; 
	while(spideron == 1)
	{
	Values = GetValues();
		for (int i=0;i<3;i++)
		{
		TempArray[i] = static_cast<float>(Values[i])/MaxVal[i];
		}
		for(int j=0;j<3;j++)
			{
				if (TempArray[j] > TempMax )
				{
					TempMax = TempArray[j];
				}
			}
	}
	
}

