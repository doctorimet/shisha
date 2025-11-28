#include "pch.h"
#include "MainMenu.xaml.h"
#if __has_include("MainMenu.g.cpp")
#include "MainMenu.g.cpp"
#endif

#include "WorldCreator.xaml.h"
#include "MainWindow.xaml.h"
#include "Virus.h"
#include <winrt/Windows.Storage.h>

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Dispatching;
using namespace winrt::Windows::Storage;

namespace winrt::VirusSimulator::implementation
{
    MainMenu::MainMenu()
    {
        InitializeComponent();
    }

    void MainMenu::StartSimulation_Click(IInspectable const&, RoutedEventArgs const&)
    {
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
        try
        {
            auto local = ApplicationData::Current().LocalFolder();
            std::string folder = winrt::to_string(local.Path());
            std::string savePath = folder + "\\simulation_save.dat";

            auto mainWindow = make<MainWindow>();
            bool ok = mainWindow.as<MainWindow>()->LoadSimulationFromPath(savePath);

            try
            {
                mainWindow.as<Window>().Activate();
            }
            catch (winrt::hresult_error const& e)
            {
                wchar_t buf[256];
                swprintf_s(buf, L"MainWindow Activate failed: 0x%08X - %ls\n", static_cast<unsigned>(e.code()), e.message().c_str());
                OutputDebugStringW(buf);
            }

            auto root = this->Content().try_as<winrt::Microsoft::UI::Xaml::FrameworkElement>();
            if (root && root.DispatcherQueue())
            {
                root.DispatcherQueue().TryEnqueue([this]() {
                    try { this->Close(); } catch (...) { OutputDebugStringW(L"MainMenu::Close() failed\n"); }
                });
            }
            else
            {
                try { this->Close(); } catch (...) { OutputDebugStringW(L"MainMenu::Close() failed\n"); }
            }

            if (!ok) OutputDebugStringW(L"LoadSimulation_Click: save file not found or failed to load\n");
        }
        catch (...)
        {
            OutputDebugStringW(L"LoadSimulation_Click failed\n");
        }
    }

    void MainMenu::Settings_Click(IInspectable const&, RoutedEventArgs const&)
    {
        // ИСПРАВЛЕНО: открывает окно симуляции с пустыми параметрами на вкладке "Государство" для редактирования скоростей и настроек
        try
        {
            auto mainWindow = make<MainWindow>();

            // Инициализируем минимальную симуляцию
            WorldParameters wp;
            wp.population = 1000;  // дефолтное значение
            Virus v = Virus::createCOVID19();
            mainWindow.as<MainWindow>()->InitializeSimulation(wp, v);

            try
            {
                mainWindow.as<Window>().Activate();
            }
            catch (winrt::hresult_error const& e)
            {
                wchar_t buf[256];
                swprintf_s(buf, L"MainWindow Activate failed: 0x%08X - %ls\n", static_cast<unsigned>(e.code()), e.message().c_str());
                OutputDebugStringW(buf);
            }

            // Откроем вкладку "Государство" (индекс 1) вместо "Вирус"
            mainWindow.as<MainWindow>()->SelectSettingsTab(1);

            auto root = this->Content().try_as<winrt::Microsoft::UI::Xaml::FrameworkElement>();
            if (root && root.DispatcherQueue())
            {
                root.DispatcherQueue().TryEnqueue([this]() {
                    try { this->Close(); } catch (...) { OutputDebugStringW(L"MainMenu::Close() failed\n"); }
                });
            }
            else
            {
                try { this->Close(); } catch (...) { OutputDebugStringW(L"MainMenu::Close() failed\n"); }
            }
        }
        catch (...)
        {
            OutputDebugStringW(L"Settings_Click failed\n");
        }
    }

    void MainMenu::Exit_Click(IInspectable const&, RoutedEventArgs const&)
    {
        this->Close();
    }
}