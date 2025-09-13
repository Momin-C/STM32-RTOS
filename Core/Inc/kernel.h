#ifndef __KERNEL_H
#define __KERNEL_H
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "main.h"
#include "stm32f4xx_hal.h"

#define SHPR2 *(uint32_t*)0xE000ED1C //for setting SVC priority, bits 31-24
#define SHPR3 *(uint32_t*)0xE000ED20 // PendSV is bits 23-16
#define _ICSR *(uint32_t*)0xE000ED04 //This lets us trigger PendSV

//#include "stm32f4xx_hal.h"

void SVC_Handler_Main( unsigned int *svc_args );
uint32_t* stack_allocator(void);
void osKernelInitialize();
void osKernelStart();
bool osCreateThread(void(*thread_function)(void*), void* argument);
bool osCreateThreadWithDeadline(void(*thread_function)(void*), void* argument, uint32_t runtime, uint32_t timeslice);
uint32_t* stack_allocator(void);
void osSched(void);
void osYield(void);



typedef struct k_thread{
	uint32_t* sp; //stack pointer
	uint32_t timeslice;
	uint32_t runtime;
	void (*thread_function)(void*); //function pointer
}thread;

#endif
