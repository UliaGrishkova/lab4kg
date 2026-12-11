#pragma once

class GameTimer
{
public:
	GameTimer();

	float TotalTime() const;
	float DeltaTime() const { return (float)deltaTime; }

	void Reset();
	void Start();
	void Stop();
	void Tick();

private:
	double secondsPerCount = 0.0;
	double deltaTime = 0.0;

	long long baseTime = 0;
	long long pausedTime = 0;
	long long stopTime = 0;
	long long prevTime = 0;
	long long currTime = 0;

	bool stopped = false;
};