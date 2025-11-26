#pragma once

#include "MainMenu.g.h"

namespace winrt::VirusSimulator::implementation
{
    struct MainMenu : MainMenuT<MainMenu>
    {
        MainMenu();

        void StartSimulation_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void LoadSimulation_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void Settings_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void Exit_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
    };
}

namespace winrt::VirusSimulator::factory_implementation
{
    struct MainMenu : MainMenuT<MainMenu, implementation::MainMenu>
    {
    };
}