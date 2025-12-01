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
        InitializeDefaultVirus();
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

        auto mainWindow = make<MainWindow>();
        mainWindow.as<MainWindow>()->InitializeSimulation(m_worldParams, m_virus);
        mainWindow.as<Window>().Activate();
        this->Close();
    }

    void VirusCreator::BackToWorld_Click(IInspectable const&, RoutedEventArgs const&)
    {
        auto worldCreator = make<WorldCreator>();
        worldCreator.as<WorldCreator>()->SetWorldParameters(m_worldParams);
        worldCreator.as<Window>().Activate();
        this->Close();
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
        m_virus.setVirusType(static_cast<VirusType>(VirusTypeCombo().SelectedIndex()));
        m_virus.setGenomeSize(static_cast<int>(GenomeSizeBox().Value()));
        m_virus.setMutationRate(static_cast<float>(MutationRateBox().Value()));
        m_virus.setR0(static_cast<float>(R0Box().Value()));
        m_virus.setBeta(static_cast<float>(BetaBox().Value()));
        m_virus.setMortalityRate(static_cast<float>(MortalityBox().Value()));
        m_virus.setIncubationPeriod(static_cast<int>(IncubationBox().Value()));
        m_virus.setInfectiousPeriod(static_cast<int>(InfectiousBox().Value()));
        m_virus.setRecoveryPeriod(static_cast<int>(RecoveryBox().Value()));
        m_virus.setAsymptomaticRate(static_cast<float>(AsymptomaticBox().Value()));
        m_virus.setHospitalizationRate(static_cast<float>(HospitalizationBox().Value()));
        m_virus.setImmunityDuration(static_cast<int>(ImmunityDurationBox().Value()));
        m_virus.setImmunityEffectiveness(static_cast<float>(ImmunityEffectivenessBox().Value()));
        m_virus.setCrossImmunity(static_cast<float>(CrossImmunityBox().Value()));
        m_virus.setMaternalImmunity(static_cast<int>(MaternalImmunityBox().Value()));

        if (AirborneCheck().IsChecked().GetBoolean()) {
            m_virus.enableTransmissionMode(TransmissionMode::Airborne, static_cast<float>(AirborneRateBox().Value()));
        }
        if (ContactCheck().IsChecked().GetBoolean()) {
            m_virus.enableTransmissionMode(TransmissionMode::Contact, static_cast<float>(ContactRateBox().Value()));
        }
        if (SurfaceCheck().IsChecked().GetBoolean()) {
            m_virus.enableTransmissionMode(TransmissionMode::Surface, static_cast<float>(SurfaceRateBox().Value()));
        }

        m_virus.setOptimalTemperature(static_cast<float>(OptimalTempBox().Value()));
        m_virus.setTemperatureRange(static_cast<float>(TempMinBox().Value()), static_cast<float>(TempMaxBox().Value()));
        m_virus.setOptimalHumidity(static_cast<float>(OptimalHumidityBox().Value()));
        m_virus.setSurfaceViability(static_cast<int>(SurfaceViabilityBox().Value()));
        m_virus.setAirViability(static_cast<int>(AirViabilityBox().Value()));
        m_virus.setUVResistance(UVResistanceCombo().SelectedIndex());

        m_virus.setAgeVulnerability(0, static_cast<float>(Age0_5Box().Value()));
        m_virus.setAgeVulnerability(1, static_cast<float>(Age6_18Box().Value()));
        m_virus.setAgeVulnerability(2, static_cast<float>(Age19_40Box().Value()));
        m_virus.setAgeVulnerability(3, static_cast<float>(Age41_65Box().Value()));
        m_virus.setAgeVulnerability(4, static_cast<float>(Age65PlusBox().Value()));
    }

    void VirusCreator::UpdateUIFromVirus()
    {
        GenomeSizeBox().Value(m_virus.getGenomeSize());
        MutationRateBox().Value(m_virus.getMutationRate());
        R0Box().Value(m_virus.getR0());
        BetaBox().Value(m_virus.getBeta());
        MortalityBox().Value(m_virus.getMortalityRate());
        IncubationBox().Value(m_virus.getIncubationPeriod());
        InfectiousBox().Value(m_virus.getInfectiousPeriod());
        RecoveryBox().Value(m_virus.getRecoveryPeriod());
        AsymptomaticBox().Value(m_virus.getAsymptomaticRate());
        HospitalizationBox().Value(m_virus.getHospitalizationRate());
        ImmunityDurationBox().Value(m_virus.getImmunityDuration());
        ImmunityEffectivenessBox().Value(m_virus.getImmunityEffectiveness());
        CrossImmunityBox().Value(m_virus.getCrossImmunity());
        MaternalImmunityBox().Value(m_virus.getMaternalImmunity());

        AirborneCheck().IsChecked(m_virus.isTransmissionModeEnabled(TransmissionMode::Airborne));
        ContactCheck().IsChecked(m_virus.isTransmissionModeEnabled(TransmissionMode::Contact));
        SurfaceCheck().IsChecked(m_virus.isTransmissionModeEnabled(TransmissionMode::Surface));

        if (m_virus.isTransmissionModeEnabled(TransmissionMode::Airborne)) {
            AirborneRateBox().Value(m_virus.getTransmissionEffectiveness(TransmissionMode::Airborne));
        }
        if (m_virus.isTransmissionModeEnabled(TransmissionMode::Contact)) {
            ContactRateBox().Value(m_virus.getTransmissionEffectiveness(TransmissionMode::Contact));
        }
        if (m_virus.isTransmissionModeEnabled(TransmissionMode::Surface)) {
            SurfaceRateBox().Value(m_virus.getTransmissionEffectiveness(TransmissionMode::Surface));
        }

        OptimalTempBox().Value(m_virus.getOptimalTemperature());
        TempMinBox().Value(m_virus.getMinTemperature());
        TempMaxBox().Value(m_virus.getMaxTemperature());
        OptimalHumidityBox().Value(m_virus.getOptimalHumidity());
        SurfaceViabilityBox().Value(m_virus.getSurfaceViability());
        AirViabilityBox().Value(m_virus.getAirViability());
        UVResistanceCombo().SelectedIndex(m_virus.getUVResistance());

        Age0_5Box().Value(m_virus.getAgeVulnerability(0));
        Age6_18Box().Value(m_virus.getAgeVulnerability(1));
        Age19_40Box().Value(m_virus.getAgeVulnerability(2));
        Age41_65Box().Value(m_virus.getAgeVulnerability(3));
        Age65PlusBox().Value(m_virus.getAgeVulnerability(4));
    }

    void VirusCreator::LoadVirusTemplate(const Virus& virus)
    {
        m_virus = virus;
        UpdateUIFromVirus();
    }
}