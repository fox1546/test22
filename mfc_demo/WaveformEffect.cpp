#include "framework.h"
#include "WaveformEffect.h"
#include <cmath>

WaveformEffect::WaveformEffect()
    : m_width(0)
    , m_height(0)
    , m_energy(0.0f)
    , m_targetEnergy(0.0f)
    , m_historySize(64)
    , m_wavePoints(256)
    , m_damping(0.92f)
    , m_sensitivity(1.8f)
{
}

WaveformEffect::~WaveformEffect()
{
}

void WaveformEffect::Initialize(int width, int height)
{
    m_width = width;
    m_height = height;
    m_waveData.resize(m_wavePoints, 0.0f);
    m_waveData2.resize(m_wavePoints, 0.0f);
    m_historyData.resize(m_historySize, 0.0f);
}

void WaveformEffect::SetSize(int width, int height)
{
    m_width = width;
    m_height = height;
}

void WaveformEffect::Reset()
{
    std::fill(m_waveData.begin(), m_waveData.end(), 0.0f);
    std::fill(m_waveData2.begin(), m_waveData2.end(), 0.0f);
    std::fill(m_historyData.begin(), m_historyData.end(), 0.0f);
    m_energy = 0.0f;
    m_targetEnergy = 0.0f;
}

void WaveformEffect::Update(float energy)
{
    m_targetEnergy = energy * m_sensitivity;
    
    m_energy += (m_targetEnergy - m_energy) * 0.15f;
    
    for (size_t i = 0; i < m_waveData.size(); ++i)
    {
        m_waveData[i] *= m_damping;
    }
    
    int centerIndex = static_cast<int>(m_waveData.size()) / 2;
    float waveWidth = 20.0f;
    
    for (size_t i = 0; i < m_waveData.size(); ++i)
    {
        float dist = static_cast<float>(abs(static_cast<int>(i) - centerIndex));
        if (dist < waveWidth)
        {
            float factor = 1.0f - (dist / waveWidth);
            factor = factor * factor;
            m_waveData[i] += m_energy * factor * 0.5f;
        }
    }
    
    float randomEnergy = m_energy * 0.3f;
    for (int i = 0; i < 5; ++i)
    {
        int idx = rand() % static_cast<int>(m_waveData.size());
        m_waveData[idx] += randomEnergy * (static_cast<float>(rand()) / RAND_MAX);
    }
    
    UpdateWaveData();
    
    for (int i = static_cast<int>(m_historyData.size()) - 1; i > 0; --i)
    {
        m_historyData[i] = m_historyData[i - 1];
    }
    m_historyData[0] = m_energy;
}

void WaveformEffect::UpdateWaveData()
{
    for (size_t i = 1; i < m_waveData.size() - 1; ++i)
    {
        m_waveData2[i] = (m_waveData[i - 1] + m_waveData[i + 1]) / 2.0f - m_waveData2[i];
        m_waveData2[i] *= m_damping;
    }
    std::swap(m_waveData, m_waveData2);
}

void WaveformEffect::Draw(HDC hdc, int x, int y, int width, int height)
{
    DrawGradientBackground(hdc, x, y, width, height);
    DrawWaveLines(hdc, x, y, width, height);
}

void WaveformEffect::DrawGradientBackground(HDC hdc, int x, int y, int width, int height)
{
    RECT rect;
    rect.left = x;
    rect.top = y;
    rect.right = x + width;
    rect.bottom = y + height;
    
    int r1 = 10, g1 = 20, b1 = 40;
    int r2 = 20, g2 = 50, b2 = 100;
    
    for (int i = 0; i < height; ++i)
    {
        float t = static_cast<float>(i) / height;
        int r = static_cast<int>(r1 + (r2 - r1) * t);
        int g = static_cast<int>(g1 + (g2 - g1) * t);
        int b = static_cast<int>(b1 + (b2 - b1) * t);
        
        HPEN hPen = CreatePen(PS_SOLID, 1, RGB(r, g, b));
        HPEN hOldPen = static_cast<HPEN>(SelectObject(hdc, hPen));
        
        MoveToEx(hdc, x, y + i, nullptr);
        LineTo(hdc, x + width, y + i);
        
        SelectObject(hdc, hOldPen);
        DeleteObject(hPen);
    }
    
    int glowAlpha = static_cast<int>(m_energy * 50);
    if (glowAlpha > 0 && glowAlpha < 255)
    {
        int centerY = y + height / 2;
        int glowHeight = static_cast<int>(m_energy * 30) + 5;
        
        for (int i = 0; i < glowHeight; ++i)
        {
            float alpha = (1.0f - static_cast<float>(i) / glowHeight) * (glowAlpha / 255.0f);
            int r = static_cast<int>(0 + 100 * alpha);
            int g = static_cast<int>(150 + 100 * alpha);
            int b = static_cast<int>(255);
            
            HPEN hPen = CreatePen(PS_SOLID, 1, RGB(r, g, b));
            HPEN hOldPen = static_cast<HPEN>(SelectObject(hdc, hPen));
            
            if (centerY - i >= y)
            {
                MoveToEx(hdc, x, centerY - i, nullptr);
                LineTo(hdc, x + width, centerY - i);
            }
            if (centerY + i < y + height)
            {
                MoveToEx(hdc, x, centerY + i, nullptr);
                LineTo(hdc, x + width, centerY + i);
            }
            
            SelectObject(hdc, hOldPen);
            DeleteObject(hPen);
        }
    }
}

void WaveformEffect::DrawWaveLines(HDC hdc, int x, int y, int width, int height)
{
    if (m_waveData.empty())
        return;
    
    int centerY = y + height / 2;
    float scaleY = static_cast<float>(height) * 0.4f;
    float stepX = static_cast<float>(width) / (m_waveData.size() - 1);
    
    HPEN hPen;
    HPEN hOldPen;
    HBRUSH hBrush;
    HBRUSH hOldBrush;
    
    hBrush = CreateSolidBrush(RGB(30, 144, 255));
    hOldBrush = static_cast<HBRUSH>(SelectObject(hdc, hBrush));
    SetBkMode(hdc, TRANSPARENT);
    
    BeginPath(hdc);
    MoveToEx(hdc, x, centerY, nullptr);
    
    for (size_t i = 0; i < m_waveData.size(); ++i)
    {
        float waveValue = m_waveData[i] * scaleY;
        int px = x + static_cast<int>(i * stepX);
        int py = centerY - static_cast<int>(waveValue);
        
        if (i == 0)
        {
            MoveToEx(hdc, px, py, nullptr);
        }
        else
        {
            LineTo(hdc, px, py);
        }
    }
    
    LineTo(hdc, x + width, centerY);
    LineTo(hdc, x, centerY);
    EndPath(hdc);
    
    FillPath(hdc);
    SelectObject(hdc, hOldBrush);
    DeleteObject(hBrush);
    
    hPen = CreatePen(PS_SOLID, 2, RGB(100, 200, 255));
    hOldPen = static_cast<HPEN>(SelectObject(hdc, hPen));
    
    MoveToEx(hdc, x, centerY, nullptr);
    for (size_t i = 0; i < m_waveData.size(); ++i)
    {
        float waveValue = m_waveData[i] * scaleY;
        int px = x + static_cast<int>(i * stepX);
        int py = centerY - static_cast<int>(waveValue);
        
        if (i == 0)
        {
            MoveToEx(hdc, px, py, nullptr);
        }
        else
        {
            LineTo(hdc, px, py);
        }
    }
    
    SelectObject(hdc, hOldPen);
    DeleteObject(hPen);
    
    hPen = CreatePen(PS_SOLID, 1, RGB(0, 255, 255));
    hOldPen = static_cast<HPEN>(SelectObject(hdc, hPen));
    
    MoveToEx(hdc, x, centerY, nullptr);
    for (size_t i = 0; i < m_waveData.size(); ++i)
    {
        float waveValue = m_waveData[i] * scaleY * 1.1f;
        int px = x + static_cast<int>(i * stepX);
        int py = centerY - static_cast<int>(waveValue);
        
        if (i == 0)
        {
            MoveToEx(hdc, px, py, nullptr);
        }
        else
        {
            LineTo(hdc, px, py);
        }
    }
    
    SelectObject(hdc, hOldPen);
    DeleteObject(hPen);
    
    if (!m_historyData.empty())
    {
        hPen = CreatePen(PS_SOLID, 1, RGB(80, 150, 200));
        hOldPen = static_cast<HPEN>(SelectObject(hdc, hPen));
        
        int histStepX = width / static_cast<int>(m_historyData.size());
        for (size_t i = 0; i < m_historyData.size(); ++i)
        {
            int barHeight = static_cast<int>(m_historyData[i] * scaleY * 0.5f);
            if (barHeight < 1) barHeight = 1;
            
            int px = x + static_cast<int>(i) * histStepX;
            int py = centerY;
            
            MoveToEx(hdc, px, py, nullptr);
            LineTo(hdc, px, py - barHeight);
            LineTo(hdc, px + histStepX - 1, py - barHeight);
            LineTo(hdc, px + histStepX - 1, py);
        }
        
        SelectObject(hdc, hOldPen);
        DeleteObject(hPen);
    }
}
