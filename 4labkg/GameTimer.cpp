#include "GameTimer.h"
#include <Windows.h>

static long long Now()
{
	LARGE_INTEGER t;
	QueryPerformanceCounter(&t);
	return t.QuadPart;
}

GameTimer::GameTimer()
{
	LARGE_INTEGER freq;
	QueryPerformanceFrequency(&freq);
	secondsPerCount = 1.0 / (double)freq.QuadPart;
}

void GameTimer::Reset()
{
	long long t = Now();
	baseTime = t;
	prevTime = t;
	currTime = t;
	stopTime = 0;
	pausedTime = 0;
	stopped = false;
}

void GameTimer::Tick()
{
	if (stopped)
	{
		deltaTime = 0.0;
		return;
	}

	currTime = Now();
	deltaTime = (currTime - prevTime) * secondsPerCount;
	prevTime = currTime;

	if (deltaTime < 0.0)
		deltaTime = 0.0;
}

void GameTimer::Stop()
{
	if (stopped)
		return;

	stopTime = Now();
	stopped = true;
}

void GameTimer::Start()
{
	if (!stopped)
		return;

	long long t = Now();
	pausedTime += t - stopTime;
	prevTime = t;
	stopTime = 0;
	stopped = false;
}

float GameTimer::TotalTime() const
{
	if (stopped)
		return (float)((stopTime - pausedTime - baseTime) * secondsPerCount);
	return (float)((currTime - pausedTime - baseTime) * secondsPerCount);
}