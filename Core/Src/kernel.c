#include <stdio.h>
#include <kernel.h>
#include <stdint.h>
#include <stdbool.h>
#include "main.h"

#define RUN_FIRST_THREAD 79
#define YIELD 55
#define STACK_SIZE 0x400

#define _Min_Stack_Size 0x4000

// Change in stm32f4xx_it.c as well
#define THREAD_TIMESLICE 100
#define THREAD_RUNTIME 100

extern void runFirstThread(void);

uint32_t* stackptr;
uint32_t* last_stack_allocated;
uint32_t* MSP_INIT_VAL = NULL;

thread threadArray[9];
uint32_t numThreadsRunning = 0;
uint32_t currentThread = 0;


void osKernelInitialize() {
    MSP_INIT_VAL = *(uint32_t**)0x0;
    stackptr = (uint32_t)MSP_INIT_VAL - 0x400;
    last_stack_allocated = stackptr;

    //set the priority of PendSV to almost the weakest
    SHPR3 |= 0xFE << 16; //shift the constant 0xFE 16 bits to set PendSV priority
    SHPR2 |= 0xFDU << 24; //Set the priority of SVC higher than PendSV
}

void osKernelStart() {
	__asm("SVC #79");
}

bool osCreateThread(void(*thread_function)(void*), void* argument) {
	uint32_t* result = stack_allocator();
	if (result) {
		stackptr = result;
	}
	else {
		return false;
	}

	*(--stackptr) = 1<<24; //A magic number, this is xPSR
	*(--stackptr) = (uint32_t)thread_function; //the function name, goes to PC register, function pointer so when thread starts it runs this function
	for (int i = 1; i <= 14; i++) {
		// Set R0 to user argument
		if (i == 6) {
			*(--stackptr) = argument;
		}
		else {
			*(--stackptr) = 0xA;
		}
	}

	threadArray[numThreadsRunning].sp = stackptr;
	threadArray[numThreadsRunning].thread_function = thread_function;
	threadArray[numThreadsRunning].timeslice = THREAD_TIMESLICE;
	threadArray[numThreadsRunning].runtime = THREAD_RUNTIME;

	numThreadsRunning+=1;
	return true;
}

bool osCreateThreadWithDeadline(void(*thread_function)(void*), void* argument, uint32_t runtime, uint32_t timeslice) {
	uint32_t* result = stack_allocator();
	if (result) {
		stackptr = result;
	}
	else {
		return false;
	}

	*(--stackptr) = 1<<24; //A magic number, this is xPSR
	*(--stackptr) = (uint32_t)thread_function; //the function name, goes to PC register, function pointer so when thread starts it runs this function
	
	for (int i = 1; i <= 14; i++) {
		// Set R0 to user argument
		if (i == 6) {
			*(--stackptr) = argument;
		}
		else {
			*(--stackptr) = 0xA;
		}
	}

	threadArray[numThreadsRunning].sp = stackptr;
	threadArray[numThreadsRunning].thread_function = thread_function;
	threadArray[numThreadsRunning].timeslice = timeslice;
	threadArray[numThreadsRunning].runtime = runtime;

	numThreadsRunning+=1;
	return true;
}

uint32_t* stack_allocator(void)
{
	if (MSP_INIT_VAL - _Min_Stack_Size < last_stack_allocated - 2*STACK_SIZE) {
		last_stack_allocated = last_stack_allocated - STACK_SIZE;
		return (uint32_t*)last_stack_allocated;
	}
	else {
		return (uint32_t*)NULL;
	}

}

void osSched(){

	threadArray[currentThread].sp = (uint32_t*)(__get_PSP() - 8*4);

	currentThread = (currentThread+1)%numThreadsRunning;

	__set_PSP(threadArray[currentThread].sp);

	return;
}

void osYield(void){
	threadArray[currentThread].runtime = THREAD_TIMESLICE;
	__asm("SVC #55");
	return;
}

void SVC_Handler_Main( unsigned int *svc_args )
	{
	unsigned int svc_number;
	/*
	* Stack contains:
	* r0, r1, r2, r3, r12, r14, the return address and xPSR
	* First argument (r0) is svc_args[0]
	*/

	svc_number = ( ( char * )svc_args[ 6 ] )[ -2 ];
	switch( svc_number )
	{
		case YIELD:
			//Pend an interrupt to do the context switch
			_ICSR |= 1<<28;
			__asm("isb");
			break;
		case RUN_FIRST_THREAD:
			__set_PSP((uint32_t)threadArray[currentThread].sp);
			runFirstThread();
			break;
		default: /* unknown SVC */
			break;
	}
}
