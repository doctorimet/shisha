#include "pch.h"
#include "MainWindow.xaml.h"
#if __has_include("MainWindow.g.cpp")
#include "MainWindow.g.cpp"
#endif
#include "EventsEditor.xaml.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Media;
using namespace Microsoft::UI::Xaml::Shapes;
using namespace Microsoft::UI::Xaml::Controls;
using namespace Microsoft::UI::Dispatching;

namespace winrt::VirusSimulator::implementation
{
    MainWindow::MainWindow()
        : m_isRunning(false)
        , m_currentSpeed(1)
    {
        InitializeComponent();
    }

    void MainWindow::InitializeSimulation(const WorldParameters& worldParams, const Virus& virus)
    {
        m_simulation = std::make_unique<Simulation>();
        m_simulation->initialize(worldParams, virus);

        auto queue = DispatcherQueue();
        m_timer = queue.CreateTimer();

        m_timer.Interval(std::chrono::milliseconds(1000));

        m_timer.Tick([this](auto&&, auto&&) {
            OnTimerTick();
            });

        UpdateUI();
    }

    void MainWindow::PlayPauseButton_Click(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_isRunning)
        {
            StopSimulationLoop();
        }
        else
        {
            StartSimulationLoop();
        }
    }

    void MainWindow::SpeedButton_Click(IInspectable const& sender, RoutedEventArgs const&)
    {
        auto button = sender.as<Button>();
        auto tag = unbox_value<int>(button.Tag());

        m_currentSpeed = tag;
        m_simulation->setSpeed(tag);

        Speed1Button().Background(tag == 1 ?
            SolidColorBrush(Microsoft::UI::Colors::LightBlue()) :
            SolidColorBrush(Microsoft::UI::Colors::Transparent()));
        Speed2Button().Background(tag == 2 ?
            SolidColorBrush(Microsoft::UI::Colors::LightBlue()) :
            SolidColorBrush(Microsoft::UI::Colors::Transparent()));
        Speed3Button().Background(tag == 3 ?
            SolidColorBrush(Microsoft::UI::Colors::LightBlue()) :
            SolidColorBrush(Microsoft::UI::Colors::Transparent()));
    }

    void MainWindow::MenuButton_Click(IInspectable const&, RoutedEventArgs const&)
    {
        // Handled by Flyout in XAML
    }

    void MainWindow::EditEventsButton_Click(IInspectable const&, RoutedEventArgs const&)
    {
        auto eventsEditor = make<EventsEditor>();
        eventsEditor.as<EventsEditor>()->SetEventProbabilities(m_simulation->getEventProbabilities());
        eventsEditor.as<Window>().Activate();
    }

    void MainWindow::StartSimulationLoop()
    {
        m_isRunning = true;
        m_simulation->start();
        m_timer.Start();

        PlayPauseButton().Content(box_value(L"⏸"));
    }

    void MainWindow::StopSimulationLoop()
    {
        m_isRunning = false;
        m_simulation->pause();
        m_timer.Stop();

        PlayPauseButton().Content(box_value(L"▶"));
    }

    void MainWindow::OnTimerTick()
    {
        if (!m_isRunning || !m_simulation)
            return;

        m_simulation->step();
        UpdateUI();
    }

    void MainWindow::UpdateUI()
    {
        UpdateStats();
        RenderMap();
        RenderChart();
    }

    void MainWindow::UpdateStats()
    {
        if (!m_simulation)
            return;

        auto stats = m_simulation->getCurrentStats();

        DateText().Text(to_hstring(m_simulation->getCurrentDate()));
        HealthyText().Text(to_hstring(stats.healthyCount));
        InfectedText().Text(to_hstring(stats.infectedCount));
        ImmuneText().Text(to_hstring(stats.immuneCount));
        DeadText().Text(to_hstring(stats.deadCount));
        R0Text().Text(to_hstring(stats.currentR0));

        TotalPopText().Text(to_hstring(stats.totalPopulation));
        HealthyCountText().Text(to_hstring(stats.healthyCount));
        InfectedCountText().Text(to_hstring(stats.infectedCount));

        auto measures = m_simulation->getActiveMeasures();
        std::vector<hstring> measuresVec;
        for (const auto& measure : measures)
        {
            measuresVec.push_back(to_hstring(measure));
        }
        ActiveMeasuresRepeater().ItemsSource(single_threaded_vector(std::move(measuresVec)));
    }

    void MainWindow::RenderMap()
    {
        auto canvas = MapCanvas();
        canvas.Children().Clear();

        if (!m_simulation)
            return;

        auto& graph = m_simulation->getPopulationGraph();
        auto visData = graph.getVisualizationData();

        float scaleX = static_cast<float>(canvas.ActualWidth()) / m_simulation->getWorldParams().width;
        float scaleY = static_cast<float>(canvas.ActualHeight()) / m_simulation->getWorldParams().height;

        for (size_t i = 0; i < visData.positions.size(); i++)
        {
            auto [x, y] = visData.positions[i];
            auto status = visData.statuses[i];

            // ИСПРАВЛЕНО: правильное создание Ellipse
            Microsoft::UI::Xaml::Shapes::Ellipse dot;
            dot.Width(3);
            dot.Height(3);

            Windows::UI::Color color;
            switch (status)
            {
            case InfectionStatus::Healthy:
                color = Microsoft::UI::Colors::Green();
                break;
            case InfectionStatus::Exposed:
                color = Microsoft::UI::Colors::Yellow();
                break;
            case InfectionStatus::InfectedAsymptomatic:
            case InfectionStatus::InfectedSymptomatic:
                color = Microsoft::UI::Colors::Red();
                break;
            case InfectionStatus::Hospitalized:
            case InfectionStatus::Critical:
                color = Microsoft::UI::Colors::DarkRed();
                break;
            case InfectionStatus::Recovered:
                color = Microsoft::UI::Colors::LightGreen();
                break;
            case InfectionStatus::Immune:
                color = Microsoft::UI::Colors::Blue();
                break;
            case InfectionStatus::Dead:
                color = Microsoft::UI::Colors::Gray();
                break;
            }

            dot.Fill(SolidColorBrush(color));

            Canvas::SetLeft(dot, x * scaleX);
            Canvas::SetTop(dot, y * scaleY);

            canvas.Children().Append(dot);
        }
    }

    void MainWindow::RenderChart()
    {
        auto canvas = ChartCanvas();
        canvas.Children().Clear();

        if (!m_simulation)
            return;

        auto stats = m_simulation->getCurrentStats();
        int day = m_simulation->getCurrentDay();

        if (day < 2)
            return;
    }
    void MainWindow::MutationCheck_Changed(IInspectable const&, RoutedEventArgs const&)
    {
        try
        {
            auto mutationRateBox = MutationRateBox();
            if (mutationRateBox)
            {
                auto isChecked = MutationCheck().IsChecked();
                mutationRateBox.IsEnabled(isChecked ? isChecked.Value() : false);
            }
        }
        catch (winrt::hresult_error const& ex)
        {
            // Игнорируем ошибку - элемент может быть еще не создан
        }
    }
}