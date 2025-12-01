#pragma once

#include "MainWindow.g.h"
#include "Simulation.h"
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Dispatching.h>
#include <memory>

namespace winrt::VirusSimulator::implementation
{
    struct MainWindow : MainWindowT<MainWindow>
    {
        MainWindow();

        // ќбработчики событий
        void PlayPauseButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void SpeedButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void MenuButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void EditEventsButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void MutationCheck_Changed(winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        // ћетоды симул€ции
        void InitializeSimulation(const WorldParameters& worldParams, const Virus& virus);
        void UpdateUI();
        void UpdateStats();
        void RenderMap();
        void RenderChart();

    private:
        std::unique_ptr<Simulation> m_simulation;
        winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer m_timer{ nullptr };
        bool m_isRunning;
        int m_currentSpeed;

        void StartSimulationLoop();
        void StopSimulationLoop();
        void OnTimerTick();
    };
}

namespace winrt::VirusSimulator::factory_implementation
{
    struct MainWindow : MainWindowT<MainWindow, implementation::MainWindow>
    {
    };
}