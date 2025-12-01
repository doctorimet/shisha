#include "pch.h"
#include "PopulationGraph.h"
#include <algorithm>

PopulationGraph::PopulationGraph()
    : m_worldWidth(1000.0f)
    , m_worldHeight(800.0f)
    , m_currentDay(0)
    , m_temperature(20.0f)
    , m_humidity(50.0f)
    , m_dist(0.0f, 1.0f)
{
    m_rng.seed(static_cast<unsigned int>(std::time(nullptr)));
}

PopulationGraph::~PopulationGraph()
{
}

void PopulationGraph::initialize(int populationSize, float worldWidth, float worldHeight)
{
    clear();
    m_worldWidth = worldWidth;
    m_worldHeight = worldHeight;

    m_spatialGrid.initialize(worldWidth, worldHeight, 50.0f);
}

void PopulationGraph::clear()
{
    m_people.clear();
    m_peopleMap.clear();
    m_statsHistory.clear();
    m_infectionChains.clear();
    m_spatialGrid.clear();
}

void PopulationGraph::addPerson(std::shared_ptr<Person> person)
{
    m_people.push_back(person);
    m_peopleMap[person->getId()] = person;
}

void PopulationGraph::removePerson(int personId)
{
    m_peopleMap.erase(personId);
    m_people.erase(
        std::remove_if(m_people.begin(), m_people.end(),
            [personId](const auto& p) { return p->getId() == personId; }),
        m_people.end()
    );
}

std::shared_ptr<Person> PopulationGraph::getPerson(int personId)
{
    auto it = m_peopleMap.find(personId);
    return (it != m_peopleMap.end()) ? it->second : nullptr;
}

void PopulationGraph::simulateDay()
{
    m_currentDay++;
    updateSpatialGrid();

    for (auto& person : m_people) {
        person->resetDailyContacts();
    }

    spreadInfectionThroughGraph();
    spreadInfectionSpatially(5.0f);
    updateAllPeople();

    if (m_virus.shouldMutate(m_currentDay)) {
        m_virus.mutate(m_currentDay);
    }

    updateStats();
    m_statsHistory.push_back(m_stats);
}

void PopulationGraph::updateAllPeople()
{
    for (auto& person : m_people) {
        person->update(m_currentDay);
    }
}

void PopulationGraph::spreadInfectionThroughGraph()
{
    auto contagiousPeople = findInfectedPeople();

    for (auto& infector : contagiousPeople) {
        if (!infector->isContagious()) continue;

        for (auto& [contact, strength] : infector->getConnections()) {
            if (contact->canBeInfected()) {
                float adjustedBeta = m_virus.getBeta() * strength;

                if (m_dist(m_rng) < adjustedBeta) {
                    if (attemptInfection(infector, contact)) {
                        recordInfection(infector->getId(), contact->getId());
                        infector->incrementContacts();
                    }
                }
            }
        }
    }
}

void PopulationGraph::spreadInfectionSpatially(float infectionRadius)
{
    auto contagiousPeople = findInfectedPeople();

    for (auto& infector : contagiousPeople) {
        if (!infector->isContagious()) continue;

        auto nearbyPeople = findPeopleInRadius(
            infector->getX(),
            infector->getY(),
            infectionRadius
        );

        for (auto& susceptible : nearbyPeople) {
            if (susceptible->getId() == infector->getId()) continue;
            if (!susceptible->canBeInfected()) continue;

            float dx = susceptible->getX() - infector->getX();
            float dy = susceptible->getY() - infector->getY();
            float distance = std::sqrt(dx * dx + dy * dy);

            float probability = calculateInfectionProbability(infector, susceptible, distance);

            if (m_dist(m_rng) < probability) {
                if (attemptInfection(infector, susceptible)) {
                    recordInfection(infector->getId(), susceptible->getId());
                    infector->incrementContacts();
                }
            }
        }
    }
}

bool PopulationGraph::attemptInfection(std::shared_ptr<Person> infector, std::shared_ptr<Person> susceptible)
{
    float transmissionRate = m_virus.getEffectiveTransmissionRate(m_temperature, m_humidity);
    float susceptibilityFactor = susceptible->getInfectionProbability(transmissionRate);

    if (m_dist(m_rng) < susceptibilityFactor) {
        susceptible->expose(m_currentDay);
        return true;
    }

    return false;
}

float PopulationGraph::calculateInfectionProbability(std::shared_ptr<Person> infector, std::shared_ptr<Person> susceptible, float distance) const
{
    float baseProbability = m_virus.getBeta();
    float distanceFactor = std::exp(-distance / 2.0f);
    return baseProbability * distanceFactor;
}

void PopulationGraph::recordInfection(int infectorId, int newInfectedId)
{
    m_infectionChains[infectorId].push_back(newInfectedId);
    m_stats.newInfectionsToday++;
}

void PopulationGraph::updateInfectionChains()
{
    // Реализация отслеживания цепочек инфекций
}

std::vector<std::shared_ptr<Person>> PopulationGraph::findInfectedPeople()
{
    std::vector<std::shared_ptr<Person>> infected;
    for (auto& person : m_people) {
        if (person->isInfected()) {
            infected.push_back(person);
        }
    }
    return infected;
}

std::vector<std::shared_ptr<Person>> PopulationGraph::findPeopleInRadius(float x, float y, float radius)
{
    std::vector<std::shared_ptr<Person>> result;
    for (auto& person : m_people) {
        float dx = person->getX() - x;
        float dy = person->getY() - y;
        float distance = std::sqrt(dx * dx + dy * dy);
        if (distance <= radius) {
            result.push_back(person);
        }
    }
    return result;
}

void PopulationGraph::updateStats()
{
    m_stats.day = m_currentDay;
    m_stats.totalPopulation = static_cast<int>(m_people.size());

    m_stats.healthyCount = 0;
    m_stats.exposedCount = 0;
    m_stats.infectedCount = 0;
    m_stats.hospitalizedCount = 0;
    m_stats.recoveredCount = 0;
    m_stats.immuneCount = 0;
    m_stats.deadCount = 0;

    m_stats.protectionLevelCounts.clear();

    for (const auto& person : m_people) {
        auto status = person->getStatus();

        switch (status) {
        case InfectionStatus::Healthy:
            m_stats.healthyCount++;
            break;
        case InfectionStatus::Exposed:
            m_stats.exposedCount++;
            break;
        case InfectionStatus::InfectedAsymptomatic:
        case InfectionStatus::InfectedSymptomatic:
            m_stats.infectedCount++;
            break;
        case InfectionStatus::Hospitalized:
        case InfectionStatus::Critical:
            m_stats.hospitalizedCount++;
            break;
        case InfectionStatus::Recovered:
            m_stats.recoveredCount++;
            break;
        case InfectionStatus::Immune:
            m_stats.immuneCount++;
            break;
        case InfectionStatus::Dead:
            m_stats.deadCount++;
            break;
        }

        m_stats.protectionLevelCounts[person->getProtectionLevel()]++;
    }

    m_stats.currentR0 = calculateCurrentR0();
}

float PopulationGraph::calculateCurrentR0() const
{
    return 0.0f; // Заглушка
}

PopulationGraph::VisualizationData PopulationGraph::getVisualizationData() const
{
    VisualizationData data;
    for (const auto& person : m_people) {
        data.positions.push_back({ person->getX(), person->getY() });
        data.statuses.push_back(person->getStatus());
    }
    return data;
}

void PopulationGraph::updateSpatialGrid()
{
    m_spatialGrid.clear();
    for (const auto& person : m_people) {
        m_spatialGrid.addPerson(person->getId(), person->getX(), person->getY());
    }
}

// Заглушки для остальных методов
void PopulationGraph::createRandomConnections(int avgConnectionsPerPerson) {}
void PopulationGraph::createSpatialConnections(float connectionRadius) {}
void PopulationGraph::createHouseholdConnections(int avgHouseholdSize) {}
void PopulationGraph::createWorkplaceConnections(int avgWorkplaceSize) {}
void PopulationGraph::createSchoolConnections(int avgClassSize) {}
void PopulationGraph::reduceConnections(float reductionFactor) {}
void PopulationGraph::removeConnectionsForQuarantined() {}
void PopulationGraph::infectRandomPeople(int count) {}
void PopulationGraph::infectPeopleAt(float x, float y, float radius, int count) {}
void PopulationGraph::simulateTransmission() {}
void PopulationGraph::implementQuarantine(float compliance) {}
void PopulationGraph::implementMaskMandate(float compliance) {}
void PopulationGraph::implementSocialDistancing(float distanceIncrease) {}
void PopulationGraph::implementLockdown(float strictness) {}
void PopulationGraph::closeSchools() {}
void PopulationGraph::closeWorkplaces() {}
void PopulationGraph::closeBorders() {}
void PopulationGraph::vaccinatePeople(int count, float effectiveness) {}
void PopulationGraph::vaccinateHighRisk(int count, float effectiveness) {}
std::vector<std::shared_ptr<Person>> PopulationGraph::getContactsOfPerson(int personId) { return {}; }
void PopulationGraph::breadthFirstSearch(int startPersonId, std::function<void(std::shared_ptr<Person>)> visitor) {}
void PopulationGraph::depthFirstSearch(int startPersonId, std::function<void(std::shared_ptr<Person>)> visitor) {}
std::vector<std::vector<int>> PopulationGraph::findConnectedComponents() { return {}; }
std::vector<int> PopulationGraph::findShortestPath(int fromId, int toId) { return {}; }
std::vector<std::shared_ptr<Person>> PopulationGraph::findSuperSpreaders(int minInfections) { return {}; }

void PopulationGraph::SpatialGrid::initialize(float worldWidth, float worldHeight, float cellSize) {}
void PopulationGraph::SpatialGrid::clear() {}
void PopulationGraph::SpatialGrid::addPerson(int id, float x, float y) {}
std::vector<int> PopulationGraph::SpatialGrid::getNeighbors(float x, float y, float radius) { return {}; }