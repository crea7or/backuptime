#pragma once

// The compressor may retain/release streams on different worker threads.
#define Z7_COM_USE_ATOMIC
#include "sdk/CPP/Common/MyCom.h"
