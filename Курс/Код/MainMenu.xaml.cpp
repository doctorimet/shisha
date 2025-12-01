#include "pch.h"
#include "MainMenu.xaml.h"
#if __has_include("MainMenu.g.cpp")
#include "MainMenu.g.cpp"
#endif

#include "WorldCreator.xaml.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::VirusSimulator::implementation
{
    MainMenu::MainMenu()
    {
        InitializeComponent();
    }

    void MainMenu::StartSimulation_Click(IInspectable const&, RoutedEventArgs const&)
    {
        // Переход к созданию мира
        auto worldCreator = make<WorldCreator>();
        worldCreator.as<Window>().Activate();
        this->Close();
    }

    void MainMenu::LoadSimulation_Click(IInspectable const&, RoutedEventArgs const&)
    {
        // Открыть диалог загрузки файла
        // TODO: Реализовать загрузку сохраненной симуляции
    }

    void MainMenu::Settings_Click(IInspectable const&, RoutedEventArgs const&)
    {
        // Открыть окно настроек
        // TODO: Реализовать окно настроек
    }

    void MainMenu::Exit_Click(IInspectable const&, RoutedEventArgs const&)
    {
        // Закрыть приложение
        this->Close();
    }
}