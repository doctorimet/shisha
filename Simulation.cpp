#include "pch.h"
#include "Simulation.h"
#include <fstream>
#include <sstream>

EventProbabilities::EventProbabilities() {
    setDefault();
}

void EventProbabilities::setDefault() {
    probabilities[SimulationEvent::QuarantineImplemented] = 25.0f;
    probabilities[SimulationEvent::BordersClosed] = 30.0f;
    probabilities[SimulationEvent::ProtestsAgainstMeasures] = 15.0f;
    probabilities[SimulationEvent::VaccineBreakthrough] = 20.0f;
    probabilities[SimulationEvent::HospitalsOverwhelmed] = 35.0f;
    probabilities[SimulationEvent::MassEvent] = 12.0f;
    probabilities[SimulationEvent::EconomicDownturn] = 40.0f;
    probabilities[SimulationEvent::NewStrainDetected] = 25.0f;
    probabilities[SimulationEvent::Heatwave] = 15.0f;
    probabilities[SimulationEvent::InfectedArrivalsFromAbroad] = 35.0f;
    probabilities[SimulationEvent::Superspreader] = 10.0f;
}

Simulation::Simulation()
    : m_running(false)
    , m_paused(false)
    , m_speed(1)
    , m_currentDay(0)
    , m_researchActive(false)
    , m_researchProgress(0)
    , m_daysToVaccine(365)
{
    m_rng.seed(static_cast<unsigned int>(std::time(nullptr)));
}

Simulation::~Simulation() {
    stop();
}

bool Simulation::initialize(const WorldParameters& worldParams, const Virus& virus) {
    m_worldParams = worldParams;
    m_startDate = worldParams.startDate;
    m_currentDay = 0;

    m_population.initialize(
        worldParams.population,
        worldParams.width,
        worldParams.height
    );

    m_population.setVirus(virus);
    m_population.setTemperature(worldParams.avgTemperature);
    m_population.setHumidity(worldParams.humidity);

    generateWorld();
    generatePopulation();
    createSocialNetwork();

    m_population.infectRandomPeople(1);

    return true;
}

void Simulation::reset() {
    m_running = false;
    m_paused = false;
    m_currentDay = 0;
    m_population.clear();
    m_activeMeasures.clear();
    m_researchActive = false;
    m_researchProgress = 0;
}

void Simulation::start() {
    m_running = true;
    m_paused = false;
}

void Simulation::pause() {
    m_paused = !m_paused;
}

void Simulation::stop() {
    m_running = false;
    m_paused = false;
}

void Simulation::setSpeed(int speed) {
    m_speed = (std::max)(1, (std::min)(3, speed));
}

void Simulation::step() {
    if (!m_running || m_paused) return;

    m_population.simulateDay();
    m_currentDay++;

    updateEnvironment();
    processRandomEvents();
    checkEventTriggers();

    if (m_researchActive) {
        m_researchProgress++;
        if (m_researchProgress >= m_daysToVaccine) {
            notifyEvent(SimulationEvent::VaccineBreakthrough,
                "Вакцина разработана!");
            m_researchActive = false;
        }
    }
}

void Simulation::stepN(int days) {
    for (int i = 0; i < days; i++) {
        step();
    }
}

int Simulation::getCurrentDay() const {
    return m_currentDay;
}

std::string Simulation::getCurrentDate() const {
    std::time_t currentTime = m_startDate + (static_cast<long long>(m_currentDay) * 24 * 60 * 60);
    std::tm timeInfo;
    localtime_s(&timeInfo, &currentTime);

    const char* months[] = {
        "января", "февраля", "марта", "апреля", "мая", "июня",
        "июля", "августа", "сентября", "октября", "ноября", "декабря"
    };

    std::ostringstream oss;
    oss << timeInfo.tm_mday << " " << months[timeInfo.tm_mon] << " " << (1900 + timeInfo.tm_year);
    return oss.str();
}

const SimulationStats& Simulation::getCurrentStats() const {
    return m_population.getStats();
}

std::vector<SimulationStats> Simulation::getStatsHistory() const {
    return m_population.getStatsHistory();
}

void Simulation::implementQuarantine(float compliance) {
    m_population.implementQuarantine(compliance);
    std::ostringstream oss;
    oss << "Карантин (" << static_cast<int>(compliance * 100) << "% соблюдение)";
    m_activeMeasures.push_back(oss.str());

    notifyEvent(SimulationEvent::QuarantineImplemented,
        "Введен карантин с уровнем соблюдения " + std::to_string(static_cast<int>(compliance * 100)) + "%");
}

void Simulation::implementMaskMandate(float compliance) {
    m_population.implementMaskMandate(compliance);
    std::ostringstream oss;
    oss << "Масочный режим (" << static_cast<int>(compliance * 100) << "%)";
    m_activeMeasures.push_back(oss.str());

    notifyEvent(SimulationEvent::QuarantineImplemented, "Введен масочный режим");
}

void Simulation::closeBorders() {
    m_population.closeBorders();
    m_activeMeasures.push_back("Закрытые границы");
    notifyEvent(SimulationEvent::BordersClosed, "Границы закрыты");
}

void Simulation::closeSchools() {
    m_population.closeSchools();
    m_activeMeasures.push_back("Закрытые школы");
}

void Simulation::closeWorkplaces() {
    m_population.closeWorkplaces();
    m_activeMeasures.push_back("Удаленная работа");
}

void Simulation::closePublicTransport() {
    m_activeMeasures.push_back("Закрытый общественный транспорт");
}

void Simulation::banFlights() {
    m_activeMeasures.push_back("Запрет авиаперелетов");
}

void Simulation::closeEntertainment() {
    m_activeMeasures.push_back("Закрытые развлекательные заведения");
}

void Simulation::accelerateResearch(float speedup) {
    m_researchActive = true;
    m_daysToVaccine = static_cast<int>(m_daysToVaccine / speedup);
    m_activeMeasures.push_back("Ускорение исследований");
}

void Simulation::massVaccination(int dailyRate) {
    m_population.vaccinatePeople(dailyRate, 0.9f);
    m_activeMeasures.push_back("Массовая вакцинация");
}

void Simulation::informationCampaign(float effectiveness) {
    m_activeMeasures.push_back("Информационная кампания");
}

void Simulation::distributeDisinfectants() {
    m_activeMeasures.push_back("Раздача дезинфектантов");
}

void Simulation::massTesting(int dailyTests) {
    m_activeMeasures.push_back("Массовое тестирование");
}

void Simulation::increaseHospitalCapacity(int additionalBeds) {
    m_activeMeasures.push_back("Увеличение койко-мест");
}

void Simulation::processRandomEvents() {
    std::uniform_real_distribution<float> dist(0.0f, 100.0f);

    for (const auto& [event, probability] : m_eventProbs.probabilities) {
        if (dist(m_rng) < probability / 365.0f) {
            handleEvent(event);
        }
    }
}

void Simulation::checkEventTriggers() {
    const auto& stats = m_population.getStats();

    if (stats.hospitalizedCount > stats.totalPopulation * 0.01f) {
        handleEvent(SimulationEvent::HospitalsOverwhelmed);
    }

    if (stats.deadCount > stats.totalPopulation * 0.02f) {
        handleEvent(SimulationEvent::EconomicDownturn);
    }
}

void Simulation::handleEvent(SimulationEvent event) {
    switch (event) {
    case SimulationEvent::Superspreader:
        m_population.infectRandomPeople(50);
        notifyEvent(event, "Обнаружен суперраспространитель! Заражено 50 человек.");
        break;

    case SimulationEvent::HospitalsOverwhelmed:
        notifyEvent(event, "Больницы переполнены!");
        break;

    case SimulationEvent::NewStrainDetected:
        notifyEvent(event, "Обнаружен новый штамм вируса!");
        break;

    case SimulationEvent::VaccineBreakthrough:
        notifyEvent(event, "Прорыв в разработке вакцины!");
        break;

    default:
        break;
    }
}

void Simulation::updateEnvironment() {
    if (m_worldParams.seasonality) {
        updateSeason();
    }
    updateTemperature();
}

void Simulation::updateTemperature() {
    float dayOfYear = static_cast<float>(m_currentDay % 365);
    float seasonalVariation = 15.0f * std::sin(2.0f * 3.14159f * dayOfYear / 365.0f);
    float newTemp = m_worldParams.avgTemperature + seasonalVariation;
    m_population.setTemperature(newTemp);
}

void Simulation::updateSeason() {
    int dayOfYear = m_currentDay % 365;

    if (dayOfYear >= 335 || dayOfYear < 60) {
        m_population.setHumidity(70.0f);
    }
    else if (dayOfYear < 152) {
        m_population.setHumidity(65.0f);
    }
    else if (dayOfYear < 244) {
        m_population.setHumidity(55.0f);
    }
    else {
        m_population.setHumidity(60.0f);
    }
}

void Simulation::generateWorld() {
    generateCities();
}

void Simulation::generateCities() {
    // Placeholder
}

void Simulation::generatePopulation() {
    // Placeholder - can be expanded later
}

void Simulation::createSocialNetwork() {
    m_population.createHouseholdConnections(m_worldParams.avgFamilySize);
    m_population.createWorkplaceConnections(30);
    m_population.createSchoolConnections(25);
    m_population.createRandomConnections(10);
    m_population.createSpatialConnections(5.0f);
}

void Simulation::notifyEvent(SimulationEvent event, const std::string& message) {
    if (m_eventCallback) {
        m_eventCallback(event, message);
    }
}

bool Simulation::save(const std::string& filename) {
    try {
        std::ofstream file(filename, std::ios::binary);
        if (!file.is_open()) return false;

        file.write(reinterpret_cast<const char*>(&m_currentDay), sizeof(m_currentDay));
        file.close();
        return true;
    }
    catch (...) {
        return false;
    }
}

bool Simulation::load(const std::string& filename) {
    try {
        std::ifstream file(filename, std::ios::binary);
        if (!file.is_open()) return false;

        file.read(reinterpret_cast<char*>(&m_currentDay), sizeof(m_currentDay));
        file.close();
        return true;
    }
    catch (...) {
        return false;
    }
}

std::string Simulation::exportToCSV() const {
    std::ostringstream oss;
    oss << "Day,Healthy,Infected,Recovered,Dead,R0\n";

    const auto& stats = m_population.getStats();
    oss << m_currentDay << ","
        << stats.healthyCount << ","
        << stats.infectedCount << ","
        << stats.recoveredCount << ","
        << stats.deadCount << ","
        << stats.currentR0 << "\n";

    return oss.str();
}

std::string Simulation::exportToJSON() const {
    std::ostringstream oss;
    const auto& stats = m_population.getStats();

    oss << "{\n";
    oss << "  \"day\": " << m_currentDay << ",\n";
    oss << "  \"healthy\": " << stats.healthyCount << ",\n";
    oss << "  \"infected\": " << stats.infectedCount << ",\n";
    oss << "  \"recovered\": " << stats.recoveredCount << ",\n";
    oss << "  \"dead\": " << stats.deadCount << ",\n";
    oss << "  \"R0\": " << stats.currentR0 << "\n";
    oss << "}\n";

    return oss.str();
}