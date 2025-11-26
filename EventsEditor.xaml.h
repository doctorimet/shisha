#pragma once

#include "EventsEditor.g.h"
#include "Simulation.h"

namespace winrt::VirusSimulator::implementation
{
    struct EventsEditor : EventsEditorT<EventsEditor>
    {
        EventsEditor();

        void Cancel_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void Apply_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);

        EventProbabilities GetEventProbabilities();
        void SetEventProbabilities(const EventProbabilities& probs);

    private:
        EventProbabilities m_eventProbs;
    };
}

namespace winrt::VirusSimulator::factory_implementation
{
    struct EventsEditor : EventsEditorT<EventsEditor, implementation::EventsEditor>
    {
    };
}