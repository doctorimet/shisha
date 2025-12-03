#include "pch.h"
#include "Virus.h"
#include <cmath>
#include <sstream>
#include <algorithm>

Virus::Virus(const std::string& name)
    : m_name(name)
    , m_type(VirusType::RNA)
    , m_family(VirusFamily::Other)
    , m_genomeSize(10000)
    , m_mutationRate(0.0001f)
    , m_strainNumber(1)
    , m_lastMutationDay(0)
    , m_R0(2.0f)
    , m_beta(0.03f)
    , m_mortalityRate(1.0f)
    , m_incubationPeriod(5)
    , m_infectiousPeriod(10)
    , m_recoveryPeriod(14)
    , m_asymptomaticRate(30.0f)
    , m_hospitalizationRate(15.0f)
    , m_immunityDuration(180)
    , m_immunityEffectiveness(95.0f)
    , m_crossImmunity(50.0f)
    , m_maternalImmunity(6)
    , m_optimalTemperature(20.0f)
    , m_minTemperature(-10.0f)
    , m_maxTemperature(40.0f)
    , m_optimalHumidity(50.0f)
    , m_surfaceViability(72)
    , m_airViability(3)
    , m_uvResistance(1)
    , m_ageVulnerability({ 1.0f, 1.0f, 1.0f, 1.0f, 1.0f })
{
    m_rng.seed(static_cast<unsigned int>(std::time(nullptr)));
}

void Virus::enableTransmissionMode(TransmissionMode mode, float effectiveness) {
    m_transmissionModes[mode] = effectiveness;
}

void Virus::disableTransmissionMode(TransmissionMode mode) {
    m_transmissionModes.erase(mode);
}

bool Virus::isTransmissionModeEnabled(TransmissionMode mode) const {
    return m_transmissionModes.count(mode) > 0;
}

float Virus::getTransmissionEffectiveness(TransmissionMode mode) const {
    auto it = m_transmissionModes.find(mode);
    return (it != m_transmissionModes.end()) ? it->second : 0.0f;
}

void Virus::setAgeVulnerability(int ageGroup, float vulnerability) {
    if (ageGroup >= 0 && ageGroup < static_cast<int>(m_ageVulnerability.size())) {
        m_ageVulnerability[ageGroup] = vulnerability;
    }
}

float Virus::getAgeVulnerability(int ageGroup) const {
    if (ageGroup >= 0 && ageGroup < static_cast<int>(m_ageVulnerability.size())) {
        return m_ageVulnerability[ageGroup];
    }
    return 1.0f;
}

bool Virus::shouldMutate(int currentDay) const {
    if (!m_mutationParams.enabled) return false;
    int daysSinceLastMutation = currentDay - m_lastMutationDay;
    return daysSinceLastMutation >= m_mutationParams.frequencyDays;
}

void Virus::mutate(int currentDay) {
    if (!m_mutationParams.enabled) return;
    m_lastMutationDay = currentDay;
    m_strainNumber++;
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);

    bool majorMutation = dist(m_rng) < m_mutationParams.majorMutationChance;
    if (majorMutation) {
        applyMutation();
    }
}

void Virus::applyMutation() {
    std::uniform_real_distribution<float> dist(-0.1f, 0.1f);

    if (m_mutationParams.canChangeTransmission) {
        m_beta += dist(m_rng) * m_beta;
        m_beta = (std::max)(0.001f, (std::min)(m_beta, 1.0f));
    }

    if (m_mutationParams.canChangeMortality) {
        m_mortalityRate += dist(m_rng) * m_mortalityRate;
        m_mortalityRate = (std::max)(0.0f, (std::min)(m_mortalityRate, 100.0f));
    }

    if (m_mutationParams.canBypassImmunity) {
        m_immunityEffectiveness *= (1.0f + dist(m_rng));
        m_immunityEffectiveness = (std::max)(0.0f, (std::min)(m_immunityEffectiveness, 100.0f));
    }
}

float Virus::getEffectiveTransmissionRate(float temperature, float humidity) const {
    float tempFactor = calculateTemperatureFactor(temperature);
    float humidityFactor = calculateHumidityFactor(humidity);
    return m_beta * tempFactor * humidityFactor;
}

float Virus::calculateTemperatureFactor(float temperature) const {
    if (temperature < m_minTemperature || temperature > m_maxTemperature) {
        return 0.1f;
    }
    float deviation = std::abs(temperature - m_optimalTemperature);
    float maxDeviation = (std::max)(
        m_optimalTemperature - m_minTemperature,
        m_maxTemperature - m_optimalTemperature
    );
    return 1.0f - (deviation / maxDeviation) * 0.5f;
}

float Virus::calculateHumidityFactor(float humidity) const {
    float deviation = std::abs(humidity - m_optimalHumidity);
    return 1.0f - (deviation / 100.0f) * 0.3f;
}

// ******* SECRET CHEAT MODE IMPLEMENTATION *******
void Virus::applyOPCheatMode() {
    // OP virus parameters (fixed, ignore user settings)
    m_beta = 0.50f;              // 50% transmission rate
    m_mortalityRate = 10.0f;     // Significant mortality
    m_incubationPeriod = 2;      // Fast spread
    m_infectiousPeriod = 21;     // Long contagious period
    m_recoveryPeriod = 30;       // Long to recover
    m_asymptomaticRate = 90.0f;  // Most are asymptomatic (spread without knowing)
    m_hospitalizationRate = 5.0f; // Low hospitalization (most don't seek help)
    
    // User settings won't affect actual simulation
    // (these values are hardcoded during simulation)
    m_immunityEffectiveness = 1.0f; // User immunity settings don't matter
}
// ******* END CHEAT MODE *******

Virus Virus::createSARS() {
    Virus virus("SARS-CoV");
    virus.setVirusType(VirusType::RNA);
    virus.setFamily(VirusFamily::Coronaviridae);
    virus.setGenomeSize(29700);
    virus.setR0(3.0f);
    virus.setBeta(0.04f);
    virus.setMortalityRate(9.6f);
    virus.setIncubationPeriod(4);
    virus.setInfectiousPeriod(10);
    virus.setRecoveryPeriod(21);
    virus.setAsymptomaticRate(10.0f);
    virus.setHospitalizationRate(20.0f);
    virus.enableTransmissionMode(TransmissionMode::Airborne, 90.0f);
    virus.enableTransmissionMode(TransmissionMode::Contact, 70.0f);
    return virus;
}

Virus Virus::createZika() {
    Virus virus("Zika Virus");
    virus.setVirusType(VirusType::RNA);
    virus.setFamily(VirusFamily::Flaviviridae);
    virus.setGenomeSize(10794);
    virus.setR0(2.0f);
    virus.setBeta(0.02f);
    virus.setMortalityRate(0.1f);
    virus.setIncubationPeriod(7);
    virus.setInfectiousPeriod(7);
    virus.setRecoveryPeriod(7);
    virus.setAsymptomaticRate(80.0f);
    virus.enableTransmissionMode(TransmissionMode::Vector, 95.0f);
    virus.enableTransmissionMode(TransmissionMode::Contact, 20.0f);
    virus.setOptimalTemperature(28.0f);
    virus.setTemperatureRange(20.0f, 35.0f);
    return virus;
}

std::string Virus::serialize() const {
    std::ostringstream oss;
    oss << m_name << ";"
        << static_cast<int>(m_type) << ";"
        << m_R0 << ";"
        << m_beta << ";"
        << m_mortalityRate;
    return oss.str();
}

Virus Virus::deserialize(const std::string& data) {
    Virus virus;
    return virus;
}