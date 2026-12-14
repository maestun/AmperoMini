/* Host-platform compatibility shim for MainDSP/Audio/global.h & global.c */
#ifndef EMU_HOST_COMPAT_CONFIG_H_
#define EMU_HOST_COMPAT_CONFIG_H_

#include <stdint.h>
#include <stddef.h>

#ifndef __IO
#define __IO volatile
#endif

#ifndef uchar
#define uchar uint8_t
#endif

#ifndef NULL
#define NULL ((void *)0)
#endif

#endif /* EMU_HOST_COMPAT_CONFIG_H_ */
