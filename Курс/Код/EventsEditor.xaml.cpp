#include "pch.h"
#include "EventsEditor.xaml.h"
#if __has_include("EventsEditor.g.cpp")
#include "EventsEditor.g.cpp"
#endif

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::VirusSimulator::implementation
{
    EventsEditor::EventsEditor()
    {
        InitializeComponent();
        m_eventProbs.setDefault();
    }

    void EventsEditor::Cancel_Click(IInspectable const&, RoutedEventArgs const&)
    {
        this->Close();
    }

    void EventsEditor::Apply_Click(IInspectable const&, RoutedEventArgs const&)
    {
        // Сохранение вероятностей
        // TODO: Передать обратно в симуляцию
        this->Close();
    }

    EventProbabilities EventsEditor::GetEventProbabilities()
    {
        // Получение значений из UI
        EventProbabilities probs;

        // TODO: Чтение значений из NumberBox'ов
        // Это требует создания большого количества элементов управления
        // В реальной реализации можно использовать биндинг данных

        return probs;
    }

    void EventsEditor::SetEventProbabilities(const EventProbabilities& probs)
    {
        m_eventProbs = probs;

        // Обновление UI с текущими значениями
        // TODO: Установка значений в NumberBox'ы
    }
}