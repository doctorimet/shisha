#pragma once
#include "VirusCreator.g.h"
#include "Simulation.h"
#include "Virus.h"

namespace winrt::VirusSimulator::implementation
{
    struct VirusCreator : VirusCreatorT<VirusCreator>
    {
        VirusCreator();

        void Template_COVID_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void Template_H1N1_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void Template_Ebola_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void Template_SARS_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void Template_Zika_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void StartSimulation_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void BackToWorld_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);

        void SetWorldParameters(const WorldParameters& params);
        Virus GetVirus();

    private:
        WorldParameters m_worldParams;
        Virus m_virus;

        void InitializeDefaultVirus();
        void CollectVirusFromUI();
        void UpdateUIFromVirus();
        void LoadVirusTemplate(const Virus& virus);

        // Обработчик Loaded у корневого FrameworkElement (добавлен)
        void OnLoaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
    };
}

namespace winrt::VirusSimulator::factory_implementation
{
    struct VirusCreator : VirusCreatorT<VirusCreator, implementation::VirusCreator>
    {
    };
}