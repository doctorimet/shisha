#pragma once
#include "PopulationGraph.h"
#include "Virus.h"
#include "Person.h"
#include <string>
#include <functional>
#include <chrono>

// Структура для параметров мира
struct WorldParameters {
    float width = 1000.0f;
    float height = 800.0f;
    int population = 1000; // changed default from 50000 to 1000
    int numCities = 5;

    // Климат
    float avgTemperature = 15.0f;
    float humidity = 60.0f;
    bool seasonality = true;

    // География
    float landPercentage = 70.0f;
    float waterPercentage = 30.0f;
    float mountainLevel = 30.0f;
    int numIslands = 3;

    // Инфраструктура
    int healthcareLevel = 2;
    int numAirports = 3;
    int numPorts = 2;
    float roadDensity = 60.0f;
    bool publicTransport = true;
    bool internationalConnections = true;

    // Социальные факторы
    float educationLevel = 70.0f;
    float trustInGovernment = 50.0f;
    float socialActivity = 65.0f;
    int avgFamilySize = 3;

    // Экономика
    int gdpLevel = 1;
    float healthBudget = 8.0f;
    float unemployment = 5.0f;

    // Дополнительно
    bool migration = true;
    bool tourism = true;
    bool randomEvents = false;
    bool extremeWeather = false;

    std::time_t startDate = std::time(nullptr);
};

// Перечисление для событий
enum class SimulationEvent {
    QuarantineImplemented,
    BordersClosed,
    ProtestsAgainstMeasures,
    AdditionalHealthcareFunding,
    PoliticalCrisis,
    VaccineBreakthrough,
    TreatmentDiscovered,
    HospitalsOverwhelmed,
    MedicalStaffShortage,
    MedicineShortage,
    InternationalAid,
    MassEvent,
    ReligiousGathering,
    IncreasedCompliance,
    PandemicFatigue,
    Misinformation,
    MassPanic,
    EconomicDownturn,
    UnemploymentRise,
    SupplyChainDisruption,
    GovernmentSupport,
    FoodShortage,
    NewStrainDetected,
    RapidTestDeveloped,
    TransmissionMechanismUnderstood,
    RiskGroupIdentified,
    VaccineTrialsStarted,
    Heatwave,
    ColdWinter,
    Flood,
    Earthquake,
    SeasonChange,
    InfectedArrivalsFromAbroad,
    InternationalCollaboration,
    PandemicDeclared,
    VaccineImports,
    TradeRestrictions,
    Superspreader,
    NursingHomeOutbreak,
    HospitalInfection,
    WorkplaceOutbreak,
    LabLeak
};

// Структура для хранения вероятностей событий
struct EventProbabilities {
    std::unordered_map<SimulationEvent, float> probabilities;

    EventProbabilities();
    void setDefault();
};

// Главный класс симуляции
class Simulation {
public:
    Simulation();
    ~Simulation();

    // Инициализация
    bool initialize(const WorldParameters& worldParams, const Virus& virus);
    void reset();

    // Управление симуляцией
    void start();
    void pause();
    void stop();
    bool isRunning() const { return m_running; }
    bool isPaused() const { return m_paused; }

    // Скорость симуляции
    void setSpeed(int speed);
    int getSpeed() const { return m_speed; }

    // Шаг симуляции
    void step();
    void stepN(int days);

    // Доступ к компонентам
    PopulationGraph& getPopulationGraph() { return m_population; }
    const PopulationGraph& getPopulationGraph() const { return m_population; }
    const WorldParameters& getWorldParams() const { return m_worldParams; }

    // Статистика
    const SimulationStats& getCurrentStats() const;
    std::vector<SimulationStats> getStatsHistory() const;

    // Время
    int getCurrentDay() const;
    std::string getCurrentDate() const;

    // События
    void setEventProbabilities(const EventProbabilities& probs) { m_eventProbs = probs; }
    const EventProbabilities& getEventProbabilities() const { return m_eventProbs; }
    void triggerEvent(SimulationEvent event);

    // Callback для событий
    using EventCallback = std::function<void(SimulationEvent, const std::string&)>;
    void setEventCallback(EventCallback callback) { m_eventCallback = callback; }

    // Государственные меры
    void implementQuarantine(float compliance);
    void implementMaskMandate(float compliance);
    void closeBorders();
    void closeSchools();
    void closeWorkplaces();
    void closePublicTransport();
    void banFlights();
    void closeEntertainment();
    void accelerateResearch(float speedup);
    void massVaccination(int dailyRate);
    void informationCampaign(float effectiveness);
    void distributeDisinfectants();
    void massTesting(int dailyTests);
    void increaseHospitalCapacity(int additionalBeds);

    // Получение активных мер
    std::vector<std::string> getActiveMeasures() const { return m_activeMeasures; }

    // Сохранение/загрузка
    bool save(const std::string& filename);
    bool load(const std::string& filename);

    // Экспорт данных
    std::string exportToCSV() const;
    std::string exportToJSON() const;

private:
    // Компоненты симуляции
    PopulationGraph m_population;
    WorldParameters m_worldParams;
    EventProbabilities m_eventProbs;

    // Состояние
    bool m_running;
    bool m_paused;
    int m_speed;
    int m_currentDay;
    std::time_t m_startDate;

    // Активные меры
    std::vector<std::string> m_activeMeasures;

    // Параметры исследования вакцины
    bool m_researchActive;
    int m_researchProgress;
    int m_daysToVaccine;

    // Callback
    EventCallback m_eventCallback;

    // Обработка событий
    void processRandomEvents();
    void checkEventTriggers();
    void handleEvent(SimulationEvent event);

    // Обновление окружающей среды
    void updateEnvironment();
    void updateTemperature();
    void updateSeason();

    // Генерация мира
    void generateWorld();
    void generateCities();
    void generatePopulation();
    void createSocialNetwork();

    // Вспомогательные методы
    void notifyEvent(SimulationEvent event, const std::string& message);

    // Случайный генератор
    std::mt19937 m_rng;
};