#pragma once

#include <vector>
#include <Windows.h>

class WaveformEffect
{
public:
    WaveformEffect();
    ~WaveformEffect();

    void Initialize(int width, int height);
    void Update(float energy);
    void Draw(HDC hdc, int x, int y, int width, int height);
    void SetSize(int width, int height);
    void Reset();

private:
    void UpdateWaveData();
    void DrawWaveLines(HDC hdc, int x, int y, int width, int height);
    void DrawGradientBackground(HDC hdc, int x, int y, int width, int height);

    std::vector<float> m_waveData;
    std::vector<float> m_waveData2;
    std::vector<float> m_historyData;
    int m_width;
    int m_height;
    float m_energy;
    float m_targetEnergy;
    int m_historySize;
    int m_wavePoints;
    float m_damping;
    float m_sensitivity;
};
