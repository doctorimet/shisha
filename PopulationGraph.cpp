#include "pch.h"
#include "PopulationGraph.h"

#include <algorithm>
#include <numeric>
#include <cmath>
#include <unordered_set>
#include <random>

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

    // Простая пространственная сетка (используется для быстрых локальных запросов)
    m_spatialGrid.initialize(worldWidth, worldHeight, 50.0f);

    // Создаём людей случайно по пространству
    m_people.reserve(populationSize);
    for (int i = 0; i < populationSize; ++i) {
        float x = m_dist(m_rng) * m_worldWidth;
        float y = m_dist(m_rng) * m_worldHeight;

        int ageIdx = static_cast<int>(std::floor(m_dist(m_rng) * 5.0f));
        if (ageIdx < 0) ageIdx = 0;
        if (ageIdx > 4) ageIdx = 4;

        int protIdx = static_cast<int>(std::floor(m_dist(m_rng) * 5.0f)) - 2;
        protIdx = std::max(-2, std::min(2, protIdx));

        auto person = std::make_shared<Person>(i, x, y, static_cast<AgeGroup>(ageIdx), static_cast<ProtectionLevel>(protIdx));
        m_people.push_back(person);
        m_peopleMap[i] = person;
        m_spatialGrid.addPerson(i, x, y);
    }

    // Обновляем начальную статистику
    updateStats();
    m_statsHistory.push_back(m_stats);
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

        for (auto& pair : infector->getConnections()) {
            auto& contact = pair.first;
            float strength = pair.second;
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

        auto neighborIds = m_spatialGrid.getNeighbors(infector->getX(), infector->getY(), infectionRadius);
        for (int id : neighborIds) {
            auto susceptible = getPerson(id);
            if (!susceptible) continue;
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

float PopulationGraph::calculateInfectionProbability(std::shared_ptr<Person> /*infector*/, std::shared_ptr<Person> /*susceptible*/, float distance) const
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
    // можно реализовать отслеживание цепочек по необходимости
}

std::vector<std::shared_ptr<Person>> PopulationGraph::findInfectedPeople()
{
    std::vector<std::shared_ptr<Person>> infected;
    infected.reserve(256);
    for (const auto& person : m_people) {
        if (person && person->isInfected()) {
            infected.push_back(person);
        }
    }
    return infected;
}

std::vector<std::shared_ptr<Person>> PopulationGraph::findPeopleInRadius(float x, float y, float radius)
{
    std::vector<std::shared_ptr<Person>> result;
    auto ids = m_spatialGrid.getNeighbors(x, y, radius);
    result.reserve(ids.size());
    
    float radiusSquared = radius * radius;
    for (int id : ids) {
        auto p = getPerson(id);
        if (p) {
            // Дополнительная проверка расстояния для точности
            float dx = p->getX() - x;
            float dy = p->getY() - y;
            if ((dx * dx + dy * dy) <= radiusSquared) {
                result.push_back(p);
            }
        }
    }
    return result;
}

void PopulationGraph::updateStats()
{
    m_stats.day = m_currentDay;
    m_stats.totalPopulation = static_cast<int>(m_people.size());

    // Инициализируем счетчики
    m_stats.healthyCount = 0;
    m_stats.exposedCount = 0;
    m_stats.infectedCount = 0;
    m_stats.hospitalizedCount = 0;
    m_stats.recoveredCount = 0;
    m_stats.immuneCount = 0;
    m_stats.deadCount = 0;

    m_stats.protectionLevelCounts.clear();
    m_stats.newInfectionsToday = 0;
    m_stats.newDeathsToday = 0;
    m_stats.newRecoveriesToday = 0;

    // Однопроходной подсчет всех статусов
    for (const auto& person : m_people) {
        if (!person) continue;
        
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
    // Рассчитываем R0 на основе активных инфекций и новых случаев
    if (m_stats.infectedCount == 0) return 0.0f;
    return 0.0f; // Заполняется при расширении функции
}

PopulationGraph::VisualizationData PopulationGraph::getVisualizationData() const
{
    VisualizationData data;
    data.positions.reserve(m_people.size());
    data.statuses.reserve(m_people.size());

    for (const auto& person : m_people) {
        if (person) {
            data.positions.push_back({ person->getX(), person->getY() });
            data.statuses.push_back(person->getStatus());
        }
    }
    return data;
}

void PopulationGraph::updateSpatialGrid()
{
    m_spatialGrid.clear();
    for (const auto& person : m_people) {
        if (person) {
            m_spatialGrid.addPerson(person->getId(), person->getX(), person->getY());
        }
    }
}

// Функции создания различных типов связей

void PopulationGraph::createRandomConnections(int avgConnectionsPerPerson)
{
    if (m_people.empty() || avgConnectionsPerPerson <= 0) return;

    int n = static_cast<int>(m_people.size());
    std::uniform_int_distribution<int> idxDist(0, n - 1);

    for (int i = 0; i < n; ++i) {
        if (!m_people[i]) continue;
        for (int k = 0; k < avgConnectionsPerPerson; ++k) {
            int j = idxDist(m_rng);
            if (j == i || !m_people[j]) continue;
            float strength = 0.1f + m_dist(m_rng) * 0.9f;
            m_people[i]->addConnection(m_people[j], strength);
            m_people[j]->addConnection(m_people[i], strength);
        }
    }
}

void PopulationGraph::createHouseholdConnections(int avgHouseholdSize)
{
    if (m_people.empty() || avgHouseholdSize < 1) return;

    // Перемешиваем индексы для случайного разбиения на домохозяйства
    int n = static_cast<int>(m_people.size());
    std::vector<int> idx(n);
    std::iota(idx.begin(), idx.end(), 0);
    std::shuffle(idx.begin(), idx.end(), m_rng);

    for (int i = 0; i < n; i += avgHouseholdSize) {
        int end = std::min(n, i + avgHouseholdSize);
        for (int a = i; a < end; ++a) {
            if (!m_people[idx[a]]) continue;
            for (int b = a + 1; b < end; ++b) {
                if (!m_people[idx[b]]) continue;
                m_people[idx[a]]->addConnection(m_people[idx[b]], 1.0f);
                m_people[idx[b]]->addConnection(m_people[idx[a]], 1.0f);
            }
        }
    }
}

void PopulationGraph::createWorkplaceConnections(int avgWorkplaceSize)
{
    if (m_people.empty() || avgWorkplaceSize < 1) return;

    int n = static_cast<int>(m_people.size());
    std::vector<int> idx(n);
    std::iota(idx.begin(), idx.end(), 0);
    std::shuffle(idx.begin(), idx.end(), m_rng);

    for (int i = 0; i < n; i += avgWorkplaceSize) {
        int end = std::min(n, i + avgWorkplaceSize);
        for (int a = i; a < end; ++a) {
            if (!m_people[idx[a]]) continue;
            for (int b = a + 1; b < end; ++b) {
                if (!m_people[idx[b]]) continue;
                float strength = 0.4f + m_dist(m_rng) * 0.6f;
                m_people[idx[a]]->addConnection(m_people[idx[b]], strength);
                m_people[idx[b]]->addConnection(m_people[idx[a]], strength);
            }
        }
    }
}

void PopulationGraph::createSchoolConnections(int avgClassSize)
{
    if (m_people.empty() || avgClassSize < 1) return;
    // Используем аналогичную логику что и workplace
    createWorkplaceConnections(avgClassSize);
}

void PopulationGraph::createSpatialConnections(float connectionRadius)
{
    if (m_people.empty() || connectionRadius <= 0.0f) return;

    for (const auto& p : m_people) {
        if (!p) continue;
        auto neighbors = m_spatialGrid.getNeighbors(p->getX(), p->getY(), connectionRadius);
        for (int id : neighbors) {
            if (id == p->getId()) continue;
            auto other = getPerson(id);
            if (!other) continue;
            float dx = other->getX() - p->getX();
            float dy = other->getY() - p->getY();
            float distSquared = dx * dx + dy * dy;
            float radiusSquared = connectionRadius * connectionRadius;
            if (distSquared > 0 && distSquared <= radiusSquared) {
                float dist = std::sqrt(distSquared);
                float strength = 0.2f + (1.0f - (dist / connectionRadius)) * 0.8f;
                p->addConnection(other, strength);
                other->addConnection(p, strength);
            }
        }
    }
}

void PopulationGraph::reduceConnections(float /*reductionFactor*/) {}
void PopulationGraph::removeConnectionsForQuarantined() {}

void PopulationGraph::infectRandomPeople(int count)
{
    if (count <= 0 || m_people.empty()) return;

    int n = static_cast<int>(m_people.size());
    std::uniform_int_distribution<int> idxDist(0, n - 1);
    std::unordered_set<int> chosen;

    int targets = std::min(count, n);
    while ((int)chosen.size() < targets) {
        int idx = idxDist(m_rng);
        if (chosen.insert(idx).second) {
            auto p = m_people[idx];
            if (p && p->canBeInfected()) {
                bool symptomatic = (m_dist(m_rng) > 0.3f);
                p->infect(m_currentDay, symptomatic);
            }
        }
    }

    updateStats();
}

void PopulationGraph::infectPeopleAt(float x, float y, float radius, int count)
{
    auto nearby = findPeopleInRadius(x, y, radius);
    if (nearby.empty() || count <= 0) return;

    std::vector<int> ids;
    ids.reserve(nearby.size());
    for (const auto& p : nearby) {
        if (p) ids.push_back(p->getId());
    }
    std::shuffle(ids.begin(), ids.end(), m_rng);

    int infected = 0;
    for (int id : ids) {
        if (infected >= count) break;
        auto p = getPerson(id);
        if (p && p->canBeInfected()) {
            bool symptomatic = (m_dist(m_rng) > 0.3f);
            p->infect(m_currentDay, symptomatic);
            infected++;
        }
    }

    updateStats();
}

void PopulationGraph::simulateTransmission() {}
void PopulationGraph::implementQuarantine(float /*compliance*/) {}
void PopulationGraph::implementMaskMandate(float /*compliance*/) {}
void PopulationGraph::implementSocialDistancing(float /*distanceIncrease*/) {}
void PopulationGraph::implementLockdown(float /*strictness*/) {}
void PopulationGraph::closeSchools() {}
void PopulationGraph::closeWorkplaces() {}
void PopulationGraph::closeBorders() {}
void PopulationGraph::vaccinatePeople(int /*count*/, float /*effectiveness*/) {}
void PopulationGraph::vaccinateHighRisk(int /*count*/, float /*effectiveness*/) {}
std::vector<std::shared_ptr<Person>> PopulationGraph::getContactsOfPerson(int /*personId*/) { return {}; }
void PopulationGraph::breadthFirstSearch(int /*startPersonId*/, std::function<void(std::shared_ptr<Person>)> /*visitor*/) {}
void PopulationGraph::depthFirstSearch(int /*startPersonId*/, std::function<void(std::shared_ptr<Person>)> /*visitor*/) {}
std::vector<std::vector<int>> PopulationGraph::findConnectedComponents() { return {}; }
std::vector<int> PopulationGraph::findShortestPath(int /*fromId*/, int /*toId*/) { return {}; }
std::vector<std::shared_ptr<Person>> PopulationGraph::findSuperSpreaders(int /*minInfections*/) { return {}; }

// SpatialGrid: Оптимизированная структура пространства
void PopulationGraph::SpatialGrid::initialize(float worldWidth, float worldHeight, float cellSizeIn)
{
    cellSize = std::max(1.0f, cellSizeIn);
    gridWidth = std::max(1, static_cast<int>(std::ceil(worldWidth / cellSize)));
    gridHeight = std::max(1, static_cast<int>(std::ceil(worldHeight / cellSize)));
    cells.clear();
    cells.resize(gridWidth);
    for (int x = 0; x < gridWidth; ++x) {
        cells[x].resize(gridHeight);
    }
}

void PopulationGraph::SpatialGrid::clear()
{
    for (auto& column : cells) {
        for (auto& cell : column) cell.clear();
    }
    cells.clear();
    gridWidth = gridHeight = 0;
    cellSize = 0.0f;
}

void PopulationGraph::SpatialGrid::addPerson(int id, float x, float y)
{
    if (gridWidth <= 0 || gridHeight <= 0) return;
    int gx = static_cast<int>(x / cellSize);
    int gy = static_cast<int>(y / cellSize);
    if (gx < 0) gx = 0;
    if (gy < 0) gy = 0;
    if (gx >= gridWidth) gx = gridWidth - 1;
    if (gy >= gridHeight) gy = gridHeight - 1;
    cells[gx][gy].push_back(id);
}

std::vector<int> PopulationGraph::SpatialGrid::getNeighbors(float x, float y, float radius)
{
    std::vector<int> result;
    if (gridWidth <= 0 || gridHeight <= 0) return result;

    int minX = static_cast<int>(std::floor((x - radius) / cellSize));
    int maxX = static_cast<int>(std::floor((x + radius) / cellSize));
    int minY = static_cast<int>(std::floor((y - radius) / cellSize));
    int maxY = static_cast<int>(std::floor((y + radius) / cellSize));

    minX = std::max(0, minX);
    minY = std::max(0, minY);
    maxX = std::min(gridWidth - 1, maxX);
    maxY = std::min(gridHeight - 1, maxY);

    for (int gx = minX; gx <= maxX; ++gx) {
        for (int gy = minY; gy <= maxY; ++gy) {
            const auto& cellIds = cells[gx][gy];
            result.insert(result.end(), cellIds.begin(), cellIds.end());
        }
    }
    return result;
}