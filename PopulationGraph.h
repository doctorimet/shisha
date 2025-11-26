#pragma once
#include "Person.h"
#include "Virus.h"
#include <vector>
#include <memory>
#include <unordered_map>
#include <random>
#include <queue>

// Структура для хранения статистики симуляции
struct SimulationStats {
    int totalPopulation = 0;
    int healthyCount = 0;
    int exposedCount = 0;
    int infectedCount = 0;
    int hospitalizedCount = 0;
    int recoveredCount = 0;
    int immuneCount = 0;
    int deadCount = 0;

    float currentR0 = 0.0f;
    int newInfectionsToday = 0;
    int newDeathsToday = 0;
    int newRecoveriesToday = 0;

    int day = 0;

    std::unordered_map<ProtectionLevel, int> protectionLevelCounts;
};

// Граф населения для моделирования распространения вируса
class PopulationGraph {
public:
    PopulationGraph();
    ~PopulationGraph();

    std::vector<SimulationStats> getStatsHistory() const { return m_statsHistory; }

    // Инициализация
    void initialize(int populationSize, float worldWidth, float worldHeight);
    void clear();

    // Управление людьми
    void addPerson(std::shared_ptr<Person> person);
    void removePerson(int personId);
    std::shared_ptr<Person> getPerson(int personId);
    const std::vector<std::shared_ptr<Person>>& getAllPeople() const { return m_people; }

    // Создание связей между людьми
    void createRandomConnections(int avgConnectionsPerPerson);
    void createSpatialConnections(float connectionRadius);
    void createHouseholdConnections(int avgHouseholdSize);
    void createWorkplaceConnections(int avgWorkplaceSize);
    void createSchoolConnections(int avgClassSize);

    // Удаление связей
    void reduceConnections(float reductionFactor);
    void removeConnectionsForQuarantined();

    // Установка вируса
    void setVirus(const Virus& virus) { m_virus = virus; }
    const Virus& getVirus() const { return m_virus; }

    // Запуск инфекции
    void infectRandomPeople(int count);
    void infectPeopleAt(float x, float y, float radius, int count);

    // Симуляция распространения
    void simulateDay();
    void simulateTransmission();
    void updateAllPeople();

    // Расчет распространения по графу
    void spreadInfectionThroughGraph();
    void spreadInfectionSpatially(float infectionRadius);

    // Государственные меры
    void implementQuarantine(float compliance);
    void implementMaskMandate(float compliance);
    void implementSocialDistancing(float distanceIncrease);
    void implementLockdown(float strictness);
    void closeSchools();
    void closeWorkplaces();
    void closeBorders();

    // Вакцинация
    void vaccinatePeople(int count, float effectiveness);
    void vaccinateHighRisk(int count, float effectiveness);

    // Статистика
    const SimulationStats& getStats() const { return m_stats; }
    void updateStats();
    float calculateCurrentR0() const;

    // Поиск и анализ
    std::vector<std::shared_ptr<Person>> findPeopleInRadius(float x, float y, float radius);
    std::vector<std::shared_ptr<Person>> findInfectedPeople();
    std::vector<std::shared_ptr<Person>> getContactsOfPerson(int personId);

    // Граф-специфичные алгоритмы
    void breadthFirstSearch(int startPersonId, std::function<void(std::shared_ptr<Person>)> visitor);
    void depthFirstSearch(int startPersonId, std::function<void(std::shared_ptr<Person>)> visitor);
    std::vector<std::vector<int>> findConnectedComponents();
    std::vector<int> findShortestPath(int fromId, int toId);

    // Анализ "суперраспространителей"
    std::vector<std::shared_ptr<Person>> findSuperSpreaders(int minInfections);

    // Параметры симуляции
    void setCurrentDay(int day) { m_currentDay = day; }
    int getCurrentDay() const { return m_currentDay; }

    void setTemperature(float temp) { m_temperature = temp; }
    float getTemperature() const { return m_temperature; }

    void setHumidity(float humidity) { m_humidity = humidity; }
    float getHumidity() const { return m_humidity; }

    // Экспорт данных для визуализации
    struct VisualizationData {
        std::vector<std::pair<float, float>> positions;
        std::vector<InfectionStatus> statuses;
        std::vector<std::pair<int, int>> connections;
    };
    VisualizationData getVisualizationData() const;

private:
    // Основные данные
    std::vector<std::shared_ptr<Person>> m_people;
    std::unordered_map<int, std::shared_ptr<Person>> m_peopleMap;

    Virus m_virus;

    // Параметры мира
    float m_worldWidth;
    float m_worldHeight;

    // Параметры симуляции
    int m_currentDay;
    float m_temperature;
    float m_humidity;

    // Статистика
    SimulationStats m_stats;
    std::vector<SimulationStats> m_statsHistory;

    // Отслеживание новых инфекций
    std::unordered_map<int, std::vector<int>> m_infectionChains;

    // Случайный генератор
    std::mt19937 m_rng;
    std::uniform_real_distribution<float> m_dist;

    // Вспомогательные методы
    bool attemptInfection(std::shared_ptr<Person> infector, std::shared_ptr<Person> susceptible);
    float calculateInfectionProbability(std::shared_ptr<Person> infector, std::shared_ptr<Person> susceptible, float distance) const;
    void recordInfection(int infectorId, int newInfectedId);
    void updateInfectionChains();

    // Пространственный поиск
    struct SpatialGrid {
        int gridWidth, gridHeight;
        float cellSize;
        std::vector<std::vector<std::vector<int>>> cells;

        void initialize(float worldWidth, float worldHeight, float cellSize);
        void clear();
        void addPerson(int id, float x, float y);
        std::vector<int> getNeighbors(float x, float y, float radius);
    };

    SpatialGrid m_spatialGrid;
    void updateSpatialGrid();
};