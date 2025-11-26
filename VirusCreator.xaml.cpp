#include "pch.h"
#include "VirusCreator.xaml.h"
#if __has_include("VirusCreator.g.cpp")
#include "VirusCreator.g.cpp"
#endif
#include "MainWindow.xaml.h"
#include "WorldCreator.xaml.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::VirusSimulator::implementation
{
    VirusCreator::VirusCreator()
        : m_virus("Custom Virus")
    {
        InitializeComponent();

        // ѕодписка на Loaded/инициализаци€ уже у вас реализована Ч оставл€ем
        try
        {
            auto root = this->Content().try_as<winrt::Microsoft::UI::Xaml::FrameworkElement>();
            if (root)
            {
                root.Loaded({ this, &VirusCreator::OnLoaded });
            }
            else
            {
                InitializeDefaultVirus();
            }
        }
        catch (...) { InitializeDefaultVirus(); }
    }

    void VirusCreator::InitializeDefaultVirus()
    {
        m_virus = Virus::createCOVID19();
        UpdateUIFromVirus();
    }

    void VirusCreator::Template_COVID_Click(IInspectable const&, RoutedEventArgs const&)
    {
        LoadVirusTemplate(Virus::createCOVID19());
    }

    void VirusCreator::Template_H1N1_Click(IInspectable const&, RoutedEventArgs const&)
    {
        LoadVirusTemplate(Virus::createH1N1());
    }

    void VirusCreator::Template_Ebola_Click(IInspectable const&, RoutedEventArgs const&)
    {
        LoadVirusTemplate(Virus::createEbola());
    }

    void VirusCreator::Template_SARS_Click(IInspectable const&, RoutedEventArgs const&)
    {
        LoadVirusTemplate(Virus::createSARS());
    }

    void VirusCreator::Template_Zika_Click(IInspectable const&, RoutedEventArgs const&)
    {
        LoadVirusTemplate(Virus::createZika());
    }

    void VirusCreator::StartSimulation_Click(IInspectable const&, RoutedEventArgs const&)
    {
        CollectVirusFromUI();

        try {
            auto mainWindow = make<MainWindow>();
            mainWindow.as<MainWindow>()->InitializeSimulation(m_worldParams, m_virus);
            try {
                mainWindow.as<Window>().Activate();
            } catch (winrt::hresult_error const& e) {
                wchar_t buf[256];
                swprintf_s(buf, L"MainWindow Activate failed: 0x%08X - %ls\n", static_cast<unsigned>(e.code()), e.message().c_str());
                OutputDebugStringW(buf);
            }

            // «акрываем текущее окно через DispatcherQueue (как в WorldCreator)
            auto root = this->Content().try_as<winrt::Microsoft::UI::Xaml::FrameworkElement>();
            if (root && root.DispatcherQueue()) {
                root.DispatcherQueue().TryEnqueue([self = this]() {
                    try { self->Close(); }
                    catch (winrt::hresult_error const& e) {
                        wchar_t buf[256];
                        swprintf_s(buf, L"VirusCreator::Close() threw: 0x%08X - %ls\n", static_cast<unsigned>(e.code()), e.message().c_str());
                        OutputDebugStringW(buf);
                    }
                });
            } else {
                try { this->Close(); }
                catch (winrt::hresult_error const& e) {
                    wchar_t buf[256];
                    swprintf_s(buf, L"VirusCreator::Close() (sync) threw: 0x%08X - %ls\n", static_cast<unsigned>(e.code()), e.message().c_str());
                    OutputDebugStringW(buf);
                }
            }
        } catch (winrt::hresult_error const& e) {
            OutputDebugStringW(L"StartSimulation_Click failed: ");
            OutputDebugStringW(e.message().c_str());
            OutputDebugStringW(L"\n");
        }
    }

    void VirusCreator::BackToWorld_Click(IInspectable const&, RoutedEventArgs const&)
    {
        auto worldCreator = make<WorldCreator>();
        worldCreator.as<WorldCreator>()->SetWorldParameters(m_worldParams);
        try {
            worldCreator.as<Window>().Activate();
        } catch (winrt::hresult_error const& e) {
            wchar_t buf[256];
            swprintf_s(buf, L"WorldCreator Activate failed: 0x%08X - %ls\n", static_cast<unsigned>(e.code()), e.message().c_str());
            OutputDebugStringW(buf);
        }

        auto root = this->Content().try_as<winrt::Microsoft::UI::Xaml::FrameworkElement>();
        if (root && root.DispatcherQueue()) {
            root.DispatcherQueue().TryEnqueue([self = this]() {
                try { self->Close(); }
                catch (winrt::hresult_error const& e) {
                    wchar_t buf[256];
                    swprintf_s(buf, L"VirusCreator::Close() threw: 0x%08X - %ls\n", static_cast<unsigned>(e.code()), e.message().c_str());
                    OutputDebugStringW(buf);
                }
            });
        } else {
            try { this->Close(); }
            catch (winrt::hresult_error const& e) {
                wchar_t buf[256];
                swprintf_s(buf, L"VirusCreator::Close() (sync) threw: 0x%08X - %ls\n", static_cast<unsigned>(e.code()), e.message().c_str());
                OutputDebugStringW(buf);
            }
        }
    }

    void VirusCreator::SetWorldParameters(const WorldParameters& params)
    {
        m_worldParams = params;
    }

    Virus VirusCreator::GetVirus()
    {
        CollectVirusFromUI();
        return m_virus;
    }

    void VirusCreator::CollectVirusFromUI()
    {
        try
        {
            auto combo = VirusTypeCombo();
            if (combo)
            {
                int idx = combo.SelectedIndex();
                m_virus.setVirusType(static_cast<VirusType>(idx));
            }

            auto genomeBox = GenomeSizeBox();
            if (genomeBox) m_virus.setGenomeSize(static_cast<int>(genomeBox.Value()));

            auto mutationBox = MutationRateBox();
            if (mutationBox) m_virus.setMutationRate(static_cast<float>(mutationBox.Value()));

            auto r0Box = R0Box();
            if (r0Box) m_virus.setR0(static_cast<float>(r0Box.Value()));

            auto betaBox = BetaBox();
            if (betaBox) m_virus.setBeta(static_cast<float>(betaBox.Value()));

            auto mortalityBox = MortalityBox();
            if (mortalityBox) m_virus.setMortalityRate(static_cast<float>(mortalityBox.Value()));

            auto incubationBox = IncubationBox();
            if (incubationBox) m_virus.setIncubationPeriod(static_cast<int>(incubationBox.Value()));

            auto infectiousBox = InfectiousBox();
            if (infectiousBox) m_virus.setInfectiousPeriod(static_cast<int>(infectiousBox.Value()));

            auto recoveryBox = RecoveryBox();
            if (recoveryBox) m_virus.setRecoveryPeriod(static_cast<int>(recoveryBox.Value()));

            auto asymBox = AsymptomaticBox();
            if (asymBox) m_virus.setAsymptomaticRate(static_cast<float>(asymBox.Value()));

            auto hospBox = HospitalizationBox();
            if (hospBox) m_virus.setHospitalizationRate(static_cast<float>(hospBox.Value()));

            auto immDur = ImmunityDurationBox();
            if (immDur) m_virus.setImmunityDuration(static_cast<int>(immDur.Value()));

            auto immEff = ImmunityEffectivenessBox();
            if (immEff) m_virus.setImmunityEffectiveness(static_cast<float>(immEff.Value()));

            auto crossBox = CrossImmunityBox();
            if (crossBox) m_virus.setCrossImmunity(static_cast<float>(crossBox.Value()));

            auto maternalBox = MaternalImmunityBox();
            if (maternalBox) m_virus.setMaternalImmunity(static_cast<int>(maternalBox.Value()));

            // Transmission modes Ч безопасно провер€ем чекбоксы и rate boxes
            bool airborneChecked = false;
            auto acb = AirborneCheck();
            if (acb) {
                auto ref = acb.IsChecked();
                airborneChecked = ref ? ref.Value() : false;
            }
            if (airborneChecked) {
                auto rate = AirborneRateBox();
                if (rate) m_virus.enableTransmissionMode(TransmissionMode::Airborne, static_cast<float>(rate.Value()));
            }

            bool contactChecked = false;
            auto ccb = ContactCheck();
            if (ccb) {
                auto ref = ccb.IsChecked();
                contactChecked = ref ? ref.Value() : false;
            }
            if (contactChecked) {
                auto rate = ContactRateBox();
                if (rate) m_virus.enableTransmissionMode(TransmissionMode::Contact, static_cast<float>(rate.Value()));
            }

            bool surfaceChecked = false;
            auto scb = SurfaceCheck();
            if (scb) {
                auto ref = scb.IsChecked();
                surfaceChecked = ref ? ref.Value() : false;
            }
            if (surfaceChecked) {
                auto rate = SurfaceRateBox();
                if (rate) m_virus.enableTransmissionMode(TransmissionMode::Surface, static_cast<float>(rate.Value()));
            }

            auto optTemp = OptimalTempBox();
            auto tmpMin = TempMinBox();
            auto tmpMax = TempMaxBox();
            if (optTemp) m_virus.setOptimalTemperature(static_cast<float>(optTemp.Value()));
            if (tmpMin && tmpMax) m_virus.setTemperatureRange(static_cast<float>(tmpMin.Value()), static_cast<float>(tmpMax.Value()));

            auto optHum = OptimalHumidityBox();
            if (optHum) m_virus.setOptimalHumidity(static_cast<float>(optHum.Value()));

            auto surfViab = SurfaceViabilityBox();
            if (surfViab) m_virus.setSurfaceViability(static_cast<int>(surfViab.Value()));

            auto airViab = AirViabilityBox();
            if (airViab) m_virus.setAirViability(static_cast<int>(airViab.Value()));

            auto uv = UVResistanceCombo();
            if (uv) m_virus.setUVResistance(uv.SelectedIndex());

            auto a0 = Age0_5Box();
            if (a0) m_virus.setAgeVulnerability(0, static_cast<float>(a0.Value()));
            auto a1 = Age6_18Box();
            if (a1) m_virus.setAgeVulnerability(1, static_cast<float>(a1.Value()));
            auto a2 = Age19_40Box();
            if (a2) m_virus.setAgeVulnerability(2, static_cast<float>(a2.Value()));
            auto a3 = Age41_65Box();
            if (a3) m_virus.setAgeVulnerability(3, static_cast<float>(a3.Value()));
            auto a4 = Age65PlusBox();
            if (a4) m_virus.setAgeVulnerability(4, static_cast<float>(a4.Value()));
        }
        catch (winrt::hresult_error const& e)
        {
            OutputDebugStringW(L"CollectVirusFromUI threw: ");
            OutputDebugStringW(e.message().c_str());
            OutputDebugStringW(L"\n");
        }
    }

    void VirusCreator::UpdateUIFromVirus()
    {
        try
        {
            auto genomeBox = GenomeSizeBox();
            if (genomeBox) genomeBox.Value(m_virus.getGenomeSize());

            auto mutationBox = MutationRateBox();
            if (mutationBox) mutationBox.Value(m_virus.getMutationRate());

            auto r0Box = R0Box();
            if (r0Box) r0Box.Value(m_virus.getR0());

            auto betaBox = BetaBox();
            if (betaBox) betaBox.Value(m_virus.getBeta());

            auto mortalityBox = MortalityBox();
            if (mortalityBox) mortalityBox.Value(m_virus.getMortalityRate());

            auto incubationBox = IncubationBox();
            if (incubationBox) incubationBox.Value(m_virus.getIncubationPeriod());

            auto infectiousBox = InfectiousBox();
            if (infectiousBox) infectiousBox.Value(m_virus.getInfectiousPeriod());

            auto recoveryBox = RecoveryBox();
            if (recoveryBox) recoveryBox.Value(m_virus.getRecoveryPeriod());

            auto asymBox = AsymptomaticBox();
            if (asymBox) asymBox.Value(m_virus.getAsymptomaticRate());

            auto hospBox = HospitalizationBox();
            if (hospBox) hospBox.Value(m_virus.getHospitalizationRate());

            auto immDur = ImmunityDurationBox();
            if (immDur) immDur.Value(m_virus.getImmunityDuration());

            auto immEff = ImmunityEffectivenessBox();
            if (immEff) immEff.Value(m_virus.getImmunityEffectiveness());

            auto crossBox = CrossImmunityBox();
            if (crossBox) crossBox.Value(m_virus.getCrossImmunity());

            auto maternalBox = MaternalImmunityBox();
            if (maternalBox) maternalBox.Value(m_virus.getMaternalImmunity());

            auto acb = AirborneCheck();
            if (acb) acb.IsChecked(m_virus.isTransmissionModeEnabled(TransmissionMode::Airborne));

            auto ccb = ContactCheck();
            if (ccb) ccb.IsChecked(m_virus.isTransmissionModeEnabled(TransmissionMode::Contact));

            auto scb = SurfaceCheck();
            if (scb) scb.IsChecked(m_virus.isTransmissionModeEnabled(TransmissionMode::Surface));

            auto ar = AirborneRateBox();
            if (ar && m_virus.isTransmissionModeEnabled(TransmissionMode::Airborne)) ar.Value(m_virus.getTransmissionEffectiveness(TransmissionMode::Airborne));
            auto cr = ContactRateBox();
            if (cr && m_virus.isTransmissionModeEnabled(TransmissionMode::Contact)) cr.Value(m_virus.getTransmissionEffectiveness(TransmissionMode::Contact));
            auto sr = SurfaceRateBox();
            if (sr && m_virus.isTransmissionModeEnabled(TransmissionMode::Surface)) sr.Value(m_virus.getTransmissionEffectiveness(TransmissionMode::Surface));

            auto optTemp = OptimalTempBox();
            if (optTemp) optTemp.Value(m_virus.getOptimalTemperature());
            auto tmpMin = TempMinBox();
            auto tmpMax = TempMaxBox();
            if (tmpMin && tmpMax) tmpMin.Value(m_virus.getMinTemperature()), tmpMax.Value(m_virus.getMaxTemperature());

            auto optHum = OptimalHumidityBox();
            if (optHum) optHum.Value(m_virus.getOptimalHumidity());

            auto surfViab = SurfaceViabilityBox();
            if (surfViab) surfViab.Value(m_virus.getSurfaceViability());

            auto airViab = AirViabilityBox();
            if (airViab) airViab.Value(m_virus.getAirViability());

            auto uv = UVResistanceCombo();
            if (uv) uv.SelectedIndex(m_virus.getUVResistance());

            auto a0 = Age0_5Box();
            if (a0) a0.Value(m_virus.getAgeVulnerability(0));
            auto a1 = Age6_18Box();
            if (a1) a1.Value(m_virus.getAgeVulnerability(1));
            auto a2 = Age19_40Box();
            if (a2) a2.Value(m_virus.getAgeVulnerability(2));
            auto a3 = Age41_65Box();
            if (a3) a3.Value(m_virus.getAgeVulnerability(3));
            auto a4 = Age65PlusBox();
            if (a4) a4.Value(m_virus.getAgeVulnerability(4));
        }
        catch (winrt::hresult_error const& e)
        {
            OutputDebugStringW(L"UpdateUIFromVirus threw: ");
            OutputDebugStringW(e.message().c_str());
            OutputDebugStringW(L"\n");
        }
    }

    void VirusCreator::LoadVirusTemplate(const Virus& virus)
    {
        m_virus = virus;
        UpdateUIFromVirus();
    }

    // ќбработчик Loaded Ч вызываетс€ когда визуальное дерево полностью готово
    void VirusCreator::OnLoaded(IInspectable const&, RoutedEventArgs const&)
    {
        try
        {
            InitializeDefaultVirus();
        }
        catch (hresult_error const& e)
        {
            OutputDebugStringW(L"VirusCreator::InitializeDefaultVirus() threw: ");
            OutputDebugStringW(e.message().c_str());
            OutputDebugStringW(L"\n");
        }
    }
}