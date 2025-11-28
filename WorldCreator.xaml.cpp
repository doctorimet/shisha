#include "pch.h"
#include "WorldCreator.xaml.h"
#if __has_include("WorldCreator.g.cpp")
#include "WorldCreator.g.cpp"
#endif
#include "VirusCreator.xaml.h"
#include "MainMenu.xaml.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Controls;
using namespace Microsoft::UI::Xaml::Shapes;
using namespace Microsoft::UI::Xaml::Media;

namespace winrt::VirusSimulator::implementation
{
    WorldCreator::WorldCreator()
    {
        InitializeComponent();
        InitializeDefaultValues();
    }

    void WorldCreator::InitializeDefaultValues()
    {
        m_worldParams.width = 1000.0f;
        m_worldParams.height = 800.0f;
        m_worldParams.population = 1000;  // ИЗМЕНЕНО: было 50000
        m_worldParams.numCities = 5;
        m_worldParams.avgTemperature = 15.0f;
        m_worldParams.humidity = 60.0f;
        m_worldParams.seasonality = true;
        m_worldParams.landPercentage = 70.0f;
        m_worldParams.waterPercentage = 30.0f;
        m_worldParams.mountainLevel = 30.0f;
        m_worldParams.numIslands = 3;
        m_worldParams.healthcareLevel = 2;
        m_worldParams.numAirports = 3;
        m_worldParams.numPorts = 2;
        m_worldParams.roadDensity = 60.0f;
        m_worldParams.publicTransport = true;
        m_worldParams.internationalConnections = true;
        m_worldParams.educationLevel = 70.0f;
        m_worldParams.trustInGovernment = 50.0f;
        m_worldParams.socialActivity = 65.0f;
        m_worldParams.avgFamilySize = 3;
        m_worldParams.gdpLevel = 1;
        m_worldParams.healthBudget = 8.0f;
        m_worldParams.unemployment = 5.0f;
        m_worldParams.migration = true;
        m_worldParams.tourism = true;
        m_worldParams.randomEvents = false;
        m_worldParams.extremeWeather = false;
        m_worldParams.startDate = std::time(nullptr);

        UpdatePreview();
    }

    void WorldCreator::RandomWorld_Click(IInspectable const&, RoutedEventArgs const&)
    {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<float> widthDist(500.0f, 5000.0f);
        std::uniform_real_distribution<float> heightDist(400.0f, 4000.0f);
        std::uniform_int_distribution<int> popDist(500, 5000);  // ИЗМЕНЕНО: было 10000, 100000
        std::uniform_int_distribution<int> citiesDist(3, 15);
        std::uniform_real_distribution<float> tempDist(-20.0f, 35.0f);
        std::uniform_real_distribution<float> humidDist(30.0f, 90.0f);
        std::uniform_real_distribution<float> percentDist(20.0f, 80.0f);

        m_worldParams.width = widthDist(gen);
        m_worldParams.height = heightDist(gen);
        m_worldParams.population = popDist(gen);
        m_worldParams.numCities = citiesDist(gen);
        m_worldParams.avgTemperature = tempDist(gen);
        m_worldParams.humidity = humidDist(gen);
        m_worldParams.landPercentage = percentDist(gen);
        m_worldParams.waterPercentage = 100.0f - m_worldParams.landPercentage;

        UpdateUIFromParams();
        UpdatePreview();
    }

    void WorldCreator::SelectTemplate_Click(IInspectable const&, RoutedEventArgs const&)
    {
        // Handled by flyout
    }

    void WorldCreator::Template_Earth_Click(IInspectable const&, RoutedEventArgs const&)
    {
        LoadEarthTemplate();
    }

    void WorldCreator::Template_Asia_Click(IInspectable const&, RoutedEventArgs const&)
    {
        LoadAsiaTemplate();
    }

    void WorldCreator::Template_Americas_Click(IInspectable const&, RoutedEventArgs const&)
    {
        LoadAmericasTemplate();
    }

    void WorldCreator::NextToVirus_Click(IInspectable const&, RoutedEventArgs const&)
    {
        CollectParamsFromUI();

        try
        {
            auto virusCreator = make<VirusCreator>();
            virusCreator.as<VirusCreator>()->SetWorldParameters(m_worldParams);

            // Попытка активировать новое окно — логируем ошибку, если есть
            try
            {
                virusCreator.as<Window>().Activate();
            }
            catch (winrt::hresult_error const& e)
            {
                wchar_t buf[256];
                swprintf_s(buf, L"VirusCreator Activate failed: 0x%08X - %ls\n", static_cast<unsigned>(e.code()), e.message().c_str());
                OutputDebugStringW(buf);
            }

            // Закрываем текущее окно асинхронно через DispatcherQueue, чтобы избежать реэнтрантности/сбоев WinUI
            auto root = this->Content().try_as<winrt::Microsoft::UI::Xaml::FrameworkElement>();
            if (root)
            {
                auto dq = root.DispatcherQueue();
                if (dq)
                {
                    dq.TryEnqueue([this]() {
                        try
                        {
                            this->Close();
                        }
                        catch (winrt::hresult_error const& e)
                        {
                            wchar_t buf[256];
                            swprintf_s(buf, L"WorldCreator::Close() threw: 0x%08X - %ls\n", static_cast<unsigned>(e.code()), e.message().c_str());
                            OutputDebugStringW(buf);
                        }
                        catch (...)
                        {
                            OutputDebugStringW(L"WorldCreator::Close() threw unknown exception\n");
                        }
                    });
                }
                else
                {
                    try { this->Close(); }//йоу
                    catch (...)
                    {
                        OutputDebugStringW(L"WorldCreator::Close() (no dispatcher) threw\n");
                    }
                }
            }
            else
            {
                try { this->Close(); }
                catch (...)
                {
                    OutputDebugStringW(L"WorldCreator::Close() (no content) threw\n");
                }
            }
        }
        catch (winrt::hresult_error const& e)
        {
            OutputDebugStringW(L"Failed to open VirusCreator: ");
            OutputDebugStringW(e.message().c_str());
            OutputDebugStringW(L"\n");
        }
        catch (...)
        {
            OutputDebugStringW(L"Failed to open VirusCreator: unknown exception\n");
        }
    }

    void WorldCreator::BackToMenu_Click(IInspectable const&, RoutedEventArgs const&)
    {
        auto mainMenu = make<MainMenu>();
        try
        {
            mainMenu.as<Window>().Activate();
        }
        catch (winrt::hresult_error const& e)
        {
            wchar_t buf[256];
            swprintf_s(buf, L"MainMenu Activate failed: 0x%08X - %ls\n", static_cast<unsigned>(e.code()), e.message().c_str());
            OutputDebugStringW(buf);
        }

        auto root = this->Content().try_as<winrt::Microsoft::UI::Xaml::FrameworkElement>();
        if (root && root.DispatcherQueue())
        {
            root.DispatcherQueue().TryEnqueue([this]() {
                try { this->Close(); }
                catch (winrt::hresult_error const& e)
                {
                    wchar_t buf[256];
                    swprintf_s(buf, L"WorldCreator::Close() threw: 0x%08X - %ls\n", static_cast<unsigned>(e.code()), e.message().c_str());
                    OutputDebugStringW(buf);
                }
                catch (...)
                {
                    OutputDebugStringW(L"WorldCreator::Close() threw unknown exception\n");
                }
            });
        }
        else
        {
            try { this->Close(); }
            catch (...)
            {
                OutputDebugStringW(L"WorldCreator::Close() (sync) threw\n");
            }
        }
    }

    void WorldCreator::LoadEarthTemplate()
    {
        m_worldParams.width = 4000.0f;
        m_worldParams.height = 2000.0f;
        m_worldParams.population = 100000;
        m_worldParams.numCities = 20;
        m_worldParams.avgTemperature = 15.0f;
        m_worldParams.humidity = 65.0f;
        m_worldParams.landPercentage = 29.0f;
        m_worldParams.waterPercentage = 71.0f;
        m_worldParams.mountainLevel = 35.0f;
        m_worldParams.numIslands = 15;

        UpdateUIFromParams();
        UpdatePreview();
    }

    void WorldCreator::LoadAsiaTemplate()
    {
        m_worldParams.width = 2000.0f;
        m_worldParams.height = 1500.0f;
        m_worldParams.population = 150000;
        m_worldParams.numCities = 30;
        m_worldParams.avgTemperature = 18.0f;
        m_worldParams.humidity = 70.0f;
        m_worldParams.landPercentage = 85.0f;
        m_worldParams.waterPercentage = 15.0f;

        UpdateUIFromParams();
        UpdatePreview();
    }

    void WorldCreator::LoadAmericasTemplate()
    {
        m_worldParams.width = 3000.0f;
        m_worldParams.height = 2500.0f;
        m_worldParams.population = 80000;
        m_worldParams.numCities = 25;
        m_worldParams.avgTemperature = 20.0f;
        m_worldParams.humidity = 60.0f;
        m_worldParams.landPercentage = 40.0f;
        m_worldParams.waterPercentage = 60.0f;

        UpdateUIFromParams();
        UpdatePreview();
    }

    void WorldCreator::CollectParamsFromUI()
    {
        m_worldParams.width = static_cast<float>(WorldWidthBox().Value());
        m_worldParams.height = static_cast<float>(WorldHeightBox().Value());
        m_worldParams.population = static_cast<int>(PopulationBox().Value());
        m_worldParams.numCities = static_cast<int>(CitiesBox().Value());
        m_worldParams.avgTemperature = static_cast<float>(TemperatureBox().Value());
        m_worldParams.humidity = static_cast<float>(HumidityBox().Value());
        m_worldParams.seasonality = SeasonalitySwitch().IsOn();
        m_worldParams.landPercentage = static_cast<float>(LandBox().Value());
        m_worldParams.waterPercentage = static_cast<float>(WaterBox().Value());
        m_worldParams.mountainLevel = static_cast<float>(MountainsSlider().Value());
        m_worldParams.numIslands = static_cast<int>(IslandsBox().Value());
        m_worldParams.healthcareLevel = MedicineCombo().SelectedIndex();
        m_worldParams.numAirports = static_cast<int>(AirportsBox().Value());
        m_worldParams.numPorts = static_cast<int>(PortsBox().Value());
        m_worldParams.roadDensity = static_cast<float>(RoadsSlider().Value());
        m_worldParams.educationLevel = static_cast<float>(EducationSlider().Value());
        m_worldParams.trustInGovernment = static_cast<float>(TrustSlider().Value());
        m_worldParams.socialActivity = static_cast<float>(SocialActivitySlider().Value());
        m_worldParams.avgFamilySize = static_cast<int>(FamilySizeBox().Value());
        m_worldParams.gdpLevel = GDPCombo().SelectedIndex();
        m_worldParams.healthBudget = static_cast<float>(HealthBudgetBox().Value());
        m_worldParams.unemployment = static_cast<float>(UnemploymentBox().Value());
    }

    void WorldCreator::UpdateUIFromParams()
    {
        WorldWidthBox().Value(m_worldParams.width);
        WorldHeightBox().Value(m_worldParams.height);
        PopulationBox().Value(m_worldParams.population);
        CitiesBox().Value(m_worldParams.numCities);
        TemperatureBox().Value(m_worldParams.avgTemperature);
        HumidityBox().Value(m_worldParams.humidity);
        SeasonalitySwitch().IsOn(m_worldParams.seasonality);
        LandBox().Value(m_worldParams.landPercentage);
        WaterBox().Value(m_worldParams.waterPercentage);
        MountainsSlider().Value(m_worldParams.mountainLevel);
        IslandsBox().Value(m_worldParams.numIslands);
    }

    void WorldCreator::UpdatePreview()
    {
        auto canvas = WorldPreviewCanvas();
        canvas.Children().Clear();

        // правильное создание Rectangle
        Microsoft::UI::Xaml::Shapes::Rectangle waterRect;
        waterRect.Width(canvas.ActualWidth());
        waterRect.Height(canvas.ActualHeight());
        waterRect.Fill(SolidColorBrush(Microsoft::UI::Colors::LightBlue()));
        canvas.Children().Append(waterRect);

        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<float> xDist(0, static_cast<float>(canvas.ActualWidth()));
        std::uniform_real_distribution<float> yDist(0, static_cast<float>(canvas.ActualHeight()));
        std::uniform_real_distribution<float> sizeDist(50, 150);

        int numLandmasses = static_cast<int>(m_worldParams.landPercentage / 10);
        for (int i = 0; i < numLandmasses; i++)
        {
            Microsoft::UI::Xaml::Shapes::Ellipse landEllipse;
            float size = sizeDist(gen);
            landEllipse.Width(size);
            landEllipse.Height(size * 0.8f);
            landEllipse.Fill(SolidColorBrush(Microsoft::UI::Colors::Green()));

            Canvas::SetLeft(landEllipse, xDist(gen));
            Canvas::SetTop(landEllipse, yDist(gen));

            canvas.Children().Append(landEllipse);
        }
    }

    WorldParameters WorldCreator::GetWorldParameters()
    {
        return m_worldParams;
    }

    void WorldCreator::SetWorldParameters(const WorldParameters& params)
    {
        m_worldParams = params;
        UpdateUIFromParams();
        UpdatePreview();
    }
}