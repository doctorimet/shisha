#pragma once
#include "WorldCreator.g.h"
#include "Simulation.h"

namespace winrt::VirusSimulator::implementation
{
    struct WorldCreator : WorldCreatorT<WorldCreator>
    {
        WorldCreator();

        void RandomWorld_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void SelectTemplate_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void Template_Earth_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void Template_Asia_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void Template_Americas_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void NextToVirus_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void BackToMenu_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);

        WorldParameters GetWorldParameters();
        void SetWorldParameters(const WorldParameters& params);

    private:
        WorldParameters m_worldParams;

        void InitializeDefaultValues();
        void CollectParamsFromUI();
        void UpdateUIFromParams();
        void UpdatePreview();

        void LoadEarthTemplate();
        void LoadAsiaTemplate();
        void LoadAmericasTemplate();
    };
}

namespace winrt::VirusSimulator::factory_implementation
{
    struct WorldCreator : WorldCreatorT<WorldCreator, implementation::WorldCreator>
    {
    };
}