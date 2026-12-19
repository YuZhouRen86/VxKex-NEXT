#include "buildcfg.h"
#include "kxbasep.h"

//
// If strong SharedUserData spoofing is enabled, this function
// supersedes KernelBase!GetSystemTimeAsFileTime because the original
// function reads system time from SharedUserData.
//
KXBASEAPI VOID WINAPI KxBasepGetSystemTimeAsFileTimeHook(
	OUT	PFILETIME	SystemTimeAsFileTime)
{
	ASSERT (KexData->IfeoParameters.StrongVersionSpoof & KEX_STRONGSPOOF_SHAREDUSERDATA);
	NtQuerySystemTime((PLONGLONG) SystemTimeAsFileTime);
}

//
// Same as above but this function supersedes GetSystemTime when doing
// SharedUserData-based version spoofing.
//
KXBASEAPI VOID WINAPI KxBasepGetSystemTimeHook(
	OUT	PSYSTEMTIME	SystemTime)
{
	LONGLONG Time;
	TIME_FIELDS TimeFields;

	ASSERT (KexData->IfeoParameters.StrongVersionSpoof & KEX_STRONGSPOOF_SHAREDUSERDATA);

	NtQuerySystemTime(&Time);
	RtlTimeToTimeFields(&Time, &TimeFields);

	//
	// Annoyingly, the TIME_FIELDS structure is not directly compatible with
	// the SYSTEMTIME structure...
	//

	SystemTime->wYear			= TimeFields.Year;
	SystemTime->wMonth			= TimeFields.Month;
	SystemTime->wDay			= TimeFields.Day;
	SystemTime->wDayOfWeek		= TimeFields.Weekday;
	SystemTime->wHour			= TimeFields.Hour;
	SystemTime->wMinute			= TimeFields.Minute;
	SystemTime->wSecond			= TimeFields.Second;
	SystemTime->wMilliseconds	= TimeFields.Milliseconds;
}

KXBASEAPI VOID WINAPI GetSystemTimePreciseAsFileTime(
	OUT	PFILETIME	SystemTimeAsFileTime)
{
	*(PLONGLONG) SystemTimeAsFileTime = KexRtlGetSystemTimePrecise();
}

KXBASEAPI VOID WINAPI QueryUnbiasedInterruptTimePrecise(
	OUT	PULONGLONG	UnbiasedInterruptTimePrecise)
{
	QueryUnbiasedInterruptTime(UnbiasedInterruptTimePrecise);
}

KXBASEAPI VOID WINAPI QueryInterruptTime(
	OUT	PULONGLONG	InterruptTime)
{
	ULONG LowPart;
	ULONG High1Time;
	ULONG High2Time;

	//
	// The kernel updates the high part and the low part separately, because on x86
	// it is inconvenient to atomically update a 64-bit value.
	// This loop prevents a misinterpretation of the value which could be caused
	// by a race condition where the kernel updates one part and not the other.
	//

	do {
		High1Time = SharedUserData->InterruptTime.High1Time;
		LowPart = SharedUserData->InterruptTime.LowPart;
		High2Time = SharedUserData->InterruptTime.High2Time;
	} while (High1Time != High2Time);

	*InterruptTime = LowPart | ((ULONGLONG)High1Time << 32);
}

// Required for Chromium 158+. Chromium 158 uses it to check whether the pc
// has gone to sleep between calls, probably some useless telemetry crap.
KXBASEAPI VOID WINAPI QueryInterruptTimePrecise(
	OUT	PULONGLONG	InterruptTimePrecise)
{
	QueryInterruptTime(InterruptTimePrecise);
}