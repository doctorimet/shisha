#include "pch.h"
#include "MainMenu.xaml.h"
#if __has_include("MainMenu.g.cpp")
#include "MainMenu.g.cpp"
#endif

#include "WorldCreator.xaml.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Dispatching;

namespace winrt::VirusSimulator::implementation
{
    MainMenu::MainMenu()
    {
        InitializeComponent();
    }

    void MainMenu::StartSimulation_Click(IInspectable const&, RoutedEventArgs const&)
    {
        // ѕереход к созданию мира Ч открываем и закрываем текущее окно через dispatcher
        try
        {
            auto worldCreator = make<WorldCreator>();
            try
            {
                worldCreator.as<Window>().Activate();
            }
            catch (winrt::hresult_error const& e)
            {
                wchar_t buf[256];
                swprintf_s(buf, L"WorldCreator Activate failed: 0x%08X - %ls\n", static_cast<unsigned>(e.code()), e.message().c_str());
                OutputDebugStringW(buf);
            }

            auto root = this->Content().try_as<winrt::Microsoft::UI::Xaml::FrameworkElement>();
            if (root && root.DispatcherQueue())
            {
                auto dq = root.DispatcherQueue();
                dq.TryEnqueue([this]() {
                    try
                    {
                        this->Close();
                    }
                    catch (winrt::hresult_error const& e)
                    {
                        wchar_t buf[256];
                        swprintf_s(buf, L"MainMenu::Close() threw: 0x%08X - %ls\n", static_cast<unsigned>(e.code()), e.message().c_str());
                        OutputDebugStringW(buf);
                    }
                    });
            }
            else
            {
                try
                {
                    this->Close();
                }
                catch (winrt::hresult_error const& e)
                {
                    wchar_t buf[256];
                    swprintf_s(buf, L"MainMenu::Close() (sync) threw: 0x%08X - %ls\n", static_cast<unsigned>(e.code()), e.message().c_str());
                    OutputDebugStringW(buf);
                }
            }
        }
        catch (...)
        {
            OutputDebugStringW(L"StartSimulation_Click: unknown exception\n");
        }
    }

    void MainMenu::LoadSimulation_Click(IInspectable const&, RoutedEventArgs const&)
    {
        // ќткрыть диалог загрузки файла
        // TODO: –еализовать загрузку сохраненной симул€ции
    }

    void MainMenu::Settings_Click(IInspectable const&, RoutedEventArgs const&)
    {
        // ќткрыть окно настроек
        // TODO: –еализовать окно настроек
    }

    void MainMenu::Exit_Click(IInspectable const&, RoutedEventArgs const&)
    {
        // «акрыть приложение
        this->Close();
    }
}