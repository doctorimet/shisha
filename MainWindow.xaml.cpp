#include "pch.h"
#include "MainWindow.xaml.h"
#if __has_include("MainWindow.g.cpp")
#include "MainWindow.g.cpp"
#endif
#include "EventsEditor.xaml.h"
#include "WorldCreator.xaml.h"
#include "MainMenu.xaml.h"

#include <cstdlib>
#include <algorithm>
#include <fstream>
#include <unordered_map>            

#include <winrt/Windows.Storage.h>
#include <winrt/base.h>

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Media;
using namespace Microsoft::UI::Xaml::Shapes;
using namespace Microsoft::UI::Xaml::Controls;
using namespace Microsoft::UI::Dispatching;
using namespace winrt::Windows::Storage;

namespace winrt::VirusSimulator::implementation
{
    MainWindow::MainWindow()
        : m_isRunning(false)
        , m_currentSpeed(1)
        , m_displayMode(DisplayMode::Points)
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

        m_currentSpeed = m_simulation ? m_simulation->getSpeed() : 1;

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
        try
        {
            auto button = sender.as<Button>();
            int tag = m_currentSpeed;
            bool parsed = false;

            try
            {
                tag = unbox_value<int>(button.Tag());
                parsed = true;
            }
            catch (winrt::hresult_error const&)
            {
                try
                {
                    auto s = unbox_value<hstring>(button.Tag());
                    if (!s.empty())
                    {
                        long v = std::wcstol(s.c_str(), nullptr, 10);
                        if (v != 0 || s == L"0")
                        {
                            tag = static_cast<int>(v);
                            parsed = true;
                        }
                    }
                }
                catch (winrt::hresult_error const&)
                {
                }
            }

            if (!parsed)
            {
                if (auto intRef = button.Tag().try_as<winrt::Windows::Foundation::IReference<int>>())
                {
                    tag = intRef.Value();
                    parsed = true;
                }
            }

            tag = (std::max)(1, (std::min)(3, tag));
            m_currentSpeed = tag;

            if (m_simulation)
            {
                try
                {
                    m_simulation->setSpeed(tag);
                }
                catch (...) { }
            }

            auto setBg = [](Button const& b, bool active) {
                b.Background(active ? SolidColorBrush(Microsoft::UI::Colors::LightBlue()) : SolidColorBrush(Microsoft::UI::Colors::Transparent()));
            };

            setBg(Speed1Button(), tag == 1);
            setBg(Speed2Button(), tag == 2);
            setBg(Speed3Button(), tag == 3);
        }
        catch (winrt::hresult_error const&)
        {
        }
    }

    void MainWindow::MenuButton_Click(IInspectable const&, RoutedEventArgs const&)
    {
    }

    void MainWindow::EditEventsButton_Click(IInspectable const&, RoutedEventArgs const&)
    {
        if (!m_simulation) return;
        
        try {
            winrt::VirusSimulator::EventsEditor eventsEditor{};
            eventsEditor.Activate();
        }
        catch (const winrt::hresult_error& e) {
            OutputDebugStringW(L"EditEventsButton_Click error: ");
            OutputDebugStringW(e.message().c_str());
            OutputDebugStringW(L"\n");
        }
        catch (...) {
            OutputDebugStringW(L"EditEventsButton_Click failed\n");
        }
    }

    void MainWindow::StartSimulationLoop()
    {
        if (!m_simulation) return;
        m_isRunning = true;
        m_simulation->start();
        m_timer.Start();

        PlayPauseButton().Content(box_value(L"⏸"));
    }

    void MainWindow::StopSimulationLoop()
    {
        if (!m_simulation) return;
        m_isRunning = false;
        m_simulation->pause();
        m_timer.Stop();

        PlayPauseButton().Content(box_value(L"▶"));
    }

    void MainWindow::OnTimerTick()
    {
        if (!m_isRunning || !m_simulation)
            return;

        try
        {
            int steps = std::max(1, m_currentSpeed);
            m_simulation->stepN(steps);
            UpdateUI();
        }
        catch (const std::exception& e)
        {
            OutputDebugStringW(L"OnTimerTick exception: ");
            OutputDebugStringW(winrt::to_hstring(e.what()).c_str());
            OutputDebugStringW(L"\n");
        }
        catch (...)
        {
            OutputDebugStringW(L"OnTimerTick unknown exception\n");
        }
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

        try
        {
            TotalPopText().Text(to_hstring(stats.totalPopulation));
            HealthyCountText().Text(to_hstring(stats.healthyCount));
            InfectedCountText().Text(to_hstring(stats.infectedCount));
        }
        catch (...) { }

        try
        {
            auto measures = m_simulation->getActiveMeasures();
            auto measuresVec = single_threaded_vector<Windows::Foundation::IInspectable>();

            for (const auto& measure : measures)
            {
                measuresVec.Append(box_value(to_hstring(measure)));
            }

            ActiveMeasuresRepeater().ItemsSource(measuresVec);
        }
        catch (winrt::hresult_error const&)
        {
        }
    }

    void MainWindow::RenderMap()
    {
        auto canvas = MapCanvas();
        canvas.Children().Clear();

        if (!m_simulation)
            return;

        auto& graph = m_simulation->getPopulationGraph();
        const auto& people = graph.getAllPeople();

        float width = static_cast<float>(canvas.ActualWidth());
        float height = static_cast<float>(canvas.ActualHeight());
        if (width <= 0 || height <= 0) return;

        float scaleX = width / m_simulation->getWorldParams().width;
        float scaleY = height / m_simulation->getWorldParams().height;

        if (m_displayMode == DisplayMode::Heatmap)
        {
            const int cols = 50;
            const int rows = 50;
            std::vector<int> infectedCount(cols * rows, 0);

            for (const auto& p : people)
            {
                if (!p) continue;
                auto s = p->getStatus();
                if (!(s == InfectionStatus::InfectedAsymptomatic || s == InfectionStatus::InfectedSymptomatic)) continue;
                int gx = std::min(cols - 1, std::max(0, static_cast<int>(p->getX() * scaleX * cols / width)));
                int gy = std::min(rows - 1, std::max(0, static_cast<int>(p->getY() * scaleY * rows / height)));
                infectedCount[gy * cols + gx]++;
            }

            int maxCount = 1;
            for (int c : infectedCount) maxCount = std::max(maxCount, c);

            for (int y = 0; y < rows; ++y)
            {
                for (int x = 0; x < cols; ++x)
                {
                    int idx = y * cols + x;
                    float intensity = static_cast<float>(infectedCount[idx]) / static_cast<float>(maxCount);
                    if (intensity <= 0.001f) continue;

                    winrt::Microsoft::UI::Xaml::Shapes::Rectangle cell;
                    cell.Width(width / cols);
                    cell.Height(height / rows);
                    Windows::UI::Color c = Microsoft::UI::Colors::Red();
                    c.A = static_cast<unsigned char>(std::min(200.0f, intensity * 200.0f));
                    cell.Fill(SolidColorBrush(c));
                    Canvas::SetLeft(cell, x * (width / cols));
                    Canvas::SetTop(cell, y * (height / rows));
                    canvas.Children().Append(cell);
                }
            }

            return;
        }

        int limitConnectionsDraw = 500;
        int drawnConnections = 0;

        for (const auto& p : people)
        {
            if (!p) continue;

            auto status = p->getStatus();
            auto prot = p->getProtectionLevel();

            if (status == InfectionStatus::Healthy)
            {
                if (prot == ProtectionLevel::VeryLow && !m_showHealthyMinus2) continue;
                if (prot == ProtectionLevel::Low && !m_showHealthyMinus1) continue;
                if (prot == ProtectionLevel::Medium && !m_showHealthy0) continue;
                if (prot == ProtectionLevel::High && !m_showMedWorkers) continue;
                if (prot == ProtectionLevel::VeryHigh && !m_showSpecialists) continue;
            }
            else if (status == InfectionStatus::InfectedAsymptomatic || status == InfectionStatus::InfectedSymptomatic)
            {
                if (status == InfectionStatus::InfectedAsymptomatic && !m_showAsymptomatic) continue;
                if (!m_showInfected) continue;
            }
            else if (status == InfectionStatus::Recovered || status == InfectionStatus::Immune)
            {
                if (!m_showImmune) continue;
            }
            else if (status == InfectionStatus::Dead)
            {
                if (!m_showDead) continue;
            }

            float x = p->getX() * scaleX;
            float y = p->getY() * scaleY;

            auto dot = winrt::Microsoft::UI::Xaml::Shapes::Ellipse();
            dot.Width(4.0);
            dot.Height(4.0);

            Windows::UI::Color color = Microsoft::UI::Colors::Gray();
            switch (status)
            {
            case InfectionStatus::Healthy: color = Microsoft::UI::Colors::Green(); break;
            case InfectionStatus::Exposed: color = Microsoft::UI::Colors::Yellow(); break;
            case InfectionStatus::InfectedAsymptomatic:
            case InfectionStatus::InfectedSymptomatic: color = Microsoft::UI::Colors::Red(); dot.Width(6.0); dot.Height(6.0); break;
            case InfectionStatus::Hospitalized:
            case InfectionStatus::Critical: color = Microsoft::UI::Colors::DarkRed(); break;
            case InfectionStatus::Recovered: color = Microsoft::UI::Colors::LightGreen(); break;
            case InfectionStatus::Immune: color = Microsoft::UI::Colors::Blue(); break;
            case InfectionStatus::Dead: color = Microsoft::UI::Colors::Gray(); break;
            }

            dot.Fill(SolidColorBrush(color));
            Canvas::SetLeft(dot, x);
            Canvas::SetTop(dot, y);
            canvas.Children().Append(dot);

            if (m_showConnections && drawnConnections < limitConnectionsDraw)
            {
                const auto& conns = p->getConnections();
                for (const auto& pr : conns)
                {
                    if (!pr.first) continue;
                    float x2 = pr.first->getX() * scaleX;
                    float y2 = pr.first->getY() * scaleY;
                    auto line = winrt::Microsoft::UI::Xaml::Shapes::Line();
                    line.X1(x);
                    line.Y1(y);
                    line.X2(x2);
                    line.Y2(y2);
                    line.Stroke(SolidColorBrush(Microsoft::UI::Colors::LightGray()));
                    line.StrokeThickness(0.5);
                    canvas.Children().Append(line);
                    drawnConnections++;
                    if (drawnConnections >= limitConnectionsDraw) break;
                }
            }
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
        catch (winrt::hresult_error const&)
        {
        }
    }

    void MainWindow::SaveSimulation_Click(IInspectable const&, RoutedEventArgs const&)
    {
        if (!m_simulation) return;
        try {
            auto local = ApplicationData::Current().LocalFolder();
            std::string folder = winrt::to_string(local.Path());
            std::string filename = folder + "\\simulation_save.dat";
            bool ok = m_simulation->save(filename);
            if (ok) {
                OutputDebugStringW(L"Simulation saved\n");
            } else {
                OutputDebugStringW(L"Save failed\n");
            }
        }
        catch (...) { OutputDebugStringW(L"Save failed\n"); }
    }

    void MainWindow::LoadSimulation_Click(IInspectable const&, RoutedEventArgs const&)
    {
        try {
            if (!m_simulation) m_simulation = std::make_unique<Simulation>();

            auto local = ApplicationData::Current().LocalFolder();
            std::string folder = winrt::to_string(local.Path());
            std::string filename = folder + "\\simulation_save.dat";

            WorldParameters wp;
            Virus v;
            m_simulation->initialize(wp, v);

            bool ok = m_simulation->load(filename);
            if (ok) {
                UpdateUI();
                OutputDebugStringW(L"Simulation loaded\n");
            } else {
                OutputDebugStringW(L"Load failed\n");
            }
        }
        catch (...) { OutputDebugStringW(L"Load failed\n"); }
    }

    void MainWindow::NewSimulation_Click(IInspectable const&, RoutedEventArgs const&)
    {
        try {
            winrt::VirusSimulator::WorldCreator worldCreator{};
            worldCreator.Activate();

            // Use dispatcher queue to schedule close on current window
            // This prevents race conditions
            auto root = this->Content().try_as<winrt::Microsoft::UI::Xaml::FrameworkElement>();
            if (root && root.DispatcherQueue()) {
                root.DispatcherQueue().TryEnqueue([this]() {
                    try {
                        // Clear simulation to prevent dangling references
                        m_simulation.reset();
                        m_timer.Stop();

                        // Close the window safely
                        this->Close();
                    }
                    catch (const winrt::hresult_error& e) {
                        OutputDebugStringW(L"Error closing MainWindow: ");
                        OutputDebugStringW(e.message().c_str());
                        OutputDebugStringW(L"\n");
                    }
                    catch (...) {
                        OutputDebugStringW(L"Unknown error closing MainWindow\n");
                    }
                });
            }
            else {
                // Fallback: try direct close
                m_simulation.reset();
                m_timer.Stop();
                try { this->Close(); } catch(...) {}
            }
        }
        catch (const winrt::hresult_error& e) {
            OutputDebugStringW(L"NewSimulation_Click error: ");
            OutputDebugStringW(e.message().c_str());
            OutputDebugStringW(L"\n");
        }
        catch (...) {
            OutputDebugStringW(L"NewSimulation_Click failed\n");
        }
    }

    void MainWindow::ExportData_Click(IInspectable const&, RoutedEventArgs const&)
    {
        if (!m_simulation) return;
        try {
            auto csv = m_simulation->exportToCSV();
            auto local = ApplicationData::Current().LocalFolder();
            std::string folder = winrt::to_string(local.Path());
            std::string path = folder + "\\export.csv";
            std::ofstream f(path);
            if (f.is_open()) { f << csv; f.close(); OutputDebugStringW(L"Exported\n"); }
            else OutputDebugStringW(L"Export failed\n");
        }
        catch (...) { OutputDebugStringW(L"Export failed\n"); }
    }

    void MainWindow::ExitToMainMenu_Click(IInspectable const&, RoutedEventArgs const&)
    {
        try {
            winrt::VirusSimulator::MainMenu mainMenu{};
            mainMenu.Activate();

            // Use dispatcher queue to schedule close on current window
            auto root = this->Content().try_as<winrt::Microsoft::UI::Xaml::FrameworkElement>();
            if (root && root.DispatcherQueue()) {
                root.DispatcherQueue().TryEnqueue([this]() {
                    try {
                        // Clear simulation to prevent dangling references
                        m_simulation.reset();
                        m_timer.Stop();

                        // Close the window safely
                        this->Close();
                    }
                    catch (const winrt::hresult_error& e) {
                        OutputDebugStringW(L"Error closing MainWindow: ");
                        OutputDebugStringW(e.message().c_str());
                        OutputDebugStringW(L"\n");
                    }
                    catch (...) {
                        OutputDebugStringW(L"Unknown error closing MainWindow\n");
                    }
                });
            }
            else {
                // Fallback: try direct close
                m_simulation.reset();
                m_timer.Stop();
                try { this->Close(); } catch(...) {}
            }
        }
        catch (const winrt::hresult_error& e) {
            OutputDebugStringW(L"ExitToMainMenu_Click error: ");
            OutputDebugStringW(e.message().c_str());
            OutputDebugStringW(L"\n");
        }
        catch (...) {
            OutputDebugStringW(L"ExitToMainMenu_Click failed\n");
        }
    }

    void MainWindow::SettingsButton_Click(IInspectable const&, RoutedEventArgs const&)
    {
        try {
            auto tv = SettingsTabView();
            if (tv) tv.SelectedIndex(0);
        }
        catch (...) {}
    }

    void MainWindow::DisplayModeChanged(IInspectable const& sender, RoutedEventArgs const&)
    {
        try {
            auto rb = sender.try_as<RadioButton>();
            if (!rb) return;
            auto name = rb.Name();
            if (name == L"DisplayModePoints") m_displayMode = DisplayMode::Points;
            else if (name == L"DisplayModeHeat") m_displayMode = DisplayMode::Heatmap;
            else if (name == L"DisplayModeDensity") m_displayMode = DisplayMode::Density;
            else if (name == L"DisplayModeMovement") m_displayMode = DisplayMode::Movement;
            RenderMap();
        }
        catch (...) {}
    }

    void MainWindow::ClassFilterChanged(IInspectable const& sender, RoutedEventArgs const&)
    {
        try {
            auto cb = sender.try_as<CheckBox>();
            if (!cb) return;
            auto name = cb.Name();
            auto valRef = cb.IsChecked();
            bool val = valRef ? valRef.Value() : false;

            if (name == L"ShowHealthyMinus2") m_showHealthyMinus2 = val;
            else if (name == L"ShowHealthyMinus1") m_showHealthyMinus1 = val;
            else if (name == L"ShowHealthy0") m_showHealthy0 = val;
            else if (name == L"ShowMedWorkers") m_showMedWorkers = val;
            else if (name == L"ShowSpecialists") m_showSpecialists = val;
            else if (name == L"ShowInfected") m_showInfected = val;
            else if (name == L"ShowAsymptomatic") m_showAsymptomatic = val;
            else if (name == L"ShowVulnerable") m_showVulnerable = val;
            else if (name == L"ShowImmune") m_showImmune = val;
            else if (name == L"ShowDead") m_showDead = val;
            else if (name == L"ShowConnections") m_showConnections = val;
            else if (name == L"ShowAnimation") m_showAnimation = val;
            else if (name == L"ShowHotspots") m_showHotspots = val;
            else if (name == L"ShowQuarantineBorders") m_showQuarantineBorders = val;

            RenderMap();
        }
        catch (...) {}
    }

    void MainWindow::ResetCamera_Click(IInspectable const&, RoutedEventArgs const&)
    {
        RenderMap();
    }

    bool MainWindow::LoadSimulationFromPath(const std::string& path)
    {
        try
        {
            if (!m_simulation) m_simulation = std::make_unique<Simulation>();

            WorldParameters wp;
            Virus v;
            m_simulation->initialize(wp, v);

            bool ok = m_simulation->load(path);
            if (ok) UpdateUI();
            return ok;
        }
        catch (...)
        {
            return false;
        }
    }

    void MainWindow::SelectSettingsTab(int tabIndex)
    {
        try
        {
            auto tv = SettingsTabView();
            if (tv) tv.SelectedIndex(tabIndex);
        }
        catch (...) {}
    }

    void MainWindow::DetailedAnalytics_Click(IInspectable const&, RoutedEventArgs const&)
    {
        try
        {
            ExportData_Click(nullptr, winrt::Microsoft::UI::Xaml::RoutedEventArgs{});
            OutputDebugStringW(L"Analytics exported\n");
        }
        catch (...) {}
    }
}