#pragma once

#include "MainWindow.g.h"
#include "Simulation.h"
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Dispatching.h>
#include <memory>
#include <string>

namespace winrt::VirusSimulator::implementation
{
    struct MainWindow : MainWindowT<MainWindow>
    {
        MainWindow();

        // UI handlers
        void PlayPauseButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void SpeedButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void MenuButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void EditEventsButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void MutationCheck_Changed(winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);

        void SaveSimulation_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void LoadSimulation_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void NewSimulation_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void ExportData_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void ExitToMainMenu_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void SettingsButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);

        void DisplayModeChanged(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void ClassFilterChanged(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void ResetCamera_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);

        void InitializeSimulation(const WorldParameters& worldParams, const Virus& virus);
        void UpdateUI();
        void UpdateStats();
        void RenderMap();
        void RenderChart();

        void DetailedAnalytics_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);

        bool LoadSimulationFromPath(const std::string& path);
        void SelectSettingsTab(int tabIndex = 0);

    private:
        std::unique_ptr<Simulation> m_simulation;
        winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer m_timer{ nullptr };
        bool m_isRunning;
        int m_currentSpeed;

        void StartSimulationLoop();
        void StopSimulationLoop();
        void OnTimerTick();

        enum class DisplayMode { Points, Heatmap, Density, Movement };
        DisplayMode m_displayMode{ DisplayMode::Points };

        bool m_showHealthyMinus2{ true };
        bool m_showHealthyMinus1{ true };
        bool m_showHealthy0{ true };
        bool m_showMedWorkers{ true };
        bool m_showSpecialists{ true };
        bool m_showInfected{ true };
        bool m_showAsymptomatic{ true };
        bool m_showVulnerable{ true };
        bool m_showImmune{ true };
        bool m_showDead{ true };
        bool m_showConnections{ false };
        bool m_showAnimation{ false };
        bool m_showHotspots{ false };
        bool m_showQuarantineBorders{ false };
    };
}

namespace winrt::VirusSimulator::factory_implementation
{
    struct MainWindow : MainWindowT<MainWindow, implementation::MainWindow>
    {
    };
}