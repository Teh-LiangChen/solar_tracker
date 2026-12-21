#ifndef SERVO_H
#define SERVO_H

#include "shared.h"
#include "config.h"
#include "scheduler.h"

void Servo_Init(void);
void Servo_Update(void);
void Servo_Run(int8_t dir);
void Servo_Stop(void);
void Servo_HomeISR(void);

#endif /* SERVO_H */