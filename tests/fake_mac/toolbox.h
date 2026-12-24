/*
 * toolbox.h -- The part of the Mac's Toolbox that src/platform/mac uses, as
 * far as the tests play it on a PC. The Mac's own header names lead here. A
 * test defines the calls its file needs.
 */
#ifndef FAKE_TOOLBOX_H
#define FAKE_TOOLBOX_H

typedef char *Ptr;
typedef unsigned int UInt32;
typedef void *UniversalProcPtr;
typedef struct { UInt32 hi, lo; } UnsignedWide;

/* Memory Manager, low memory */
Ptr  GetApplLimit(void);
void SetApplLimit(void *limit);
void MaxApplZone(void);
Ptr  LMGetCurStackBase(void);
UInt32 LMGetTicks(void);

/* Traps, Time Manager */
enum { OSTrap, ToolTrap };
#define _Unimplemented 0xA89F
UniversalProcPtr NGetTrapAddress(unsigned short trap, int type);
void Microseconds(UnsignedWide *now);

#endif
