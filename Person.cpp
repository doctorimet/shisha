#include "pch.h"
#include "Person.h"
#include <cmath>
#include <algorithm>

Person::Person(int id, float x, float y, AgeGroup age, ProtectionLevel protection)
    : m_id(id)
    , m_x(x)
    , m_y(y)
    , m_status(InfectionStatus::Healthy)
    , m_ageGroup(age)
    , m_protectionLevel(protection)
    , m_wearingMask(false)
    , m_quarantined(false)
    , m_socialActivity(0.7f)
    , m_dayInfected(-1)
    , m_dayExposed(-1)
    , m_daysSinceInfection(0)
    , m_daysSinceExposure(0)
    , m_incubationPeriod(5)
    , m_infectiousPeriod(10)
    , m_recoveryPeriod(14)
    , m_hasImmunity(false)
    , m_immunityExpirationDay(-1)
    , m_contactsToday(0)
    , m_healthWorker(false)
    , m_essentialWorker(false)
    , m_householdSize(3)
{
    switch (age) {
    case AgeGroup::Infant: m_age = rand() % 6; break;
    case AgeGroup::Child: m_age = 6 + rand() % 13; break;
    case AgeGroup::YoungAdult: m_age = 19 + rand() % 22; break;
    case AgeGroup::Adult: m_age = 41 + rand() % 25; break;
    case AgeGroup::Elderly: m_age = 65 + rand() % 25; break;
    }

    m_vulnerability = calculateAgeVulnerability();

    if (protection == ProtectionLevel::High) {
        m_healthWorker = true;
    }
}

void Person::setPosition(float x, float y) {
    m_x = x;
    m_y = y;
}

void Person::move(float deltaX, float deltaY) {
    m_x += deltaX;
    m_y += deltaY;
}

void Person::expose(int currentDay) {
    if (m_status != InfectionStatus::Healthy || m_hasImmunity) return;

    m_status = InfectionStatus::Exposed;
    m_dayExposed = currentDay;
    m_daysSinceExposure = 0;
}

void Person::infect(int currentDay, bool symptomatic) {
    m_status = symptomatic ? InfectionStatus::InfectedSymptomatic
        : InfectionStatus::InfectedAsymptomatic;
    m_dayInfected = currentDay;
    m_daysSinceInfection = 0;
}

void Person::hospitalize(int currentDay) {
    if (!isInfected()) return;
    m_status = InfectionStatus::Hospitalized;
}

void Person::recover(int currentDay) {
    m_status = InfectionStatus::Immune;
    gainImmunity(180);
}

void Person::die(int currentDay) {
    m_status = InfectionStatus::Dead;
}

void Person::gainImmunity(int durationDays) {
    m_hasImmunity = true;
    m_immunityExpirationDay = m_dayInfected + durationDays;
}

void Person::update(int currentDay) {
    updateInfectionProgression(currentDay);
    updateImmunity(currentDay);
}

void Person::updateInfectionProgression(int currentDay) {
    switch (m_status) {
    case InfectionStatus::Exposed: {
        m_daysSinceExposure = currentDay - m_dayExposed;
        if (m_daysSinceExposure >= m_incubationPeriod) {
            bool symptomatic = (rand() % 100) > 30;
            infect(currentDay, symptomatic);
        }
        break;
    }

    case InfectionStatus::InfectedAsymptomatic:
    case InfectionStatus::InfectedSymptomatic: {
        m_daysSinceInfection = currentDay - m_dayInfected;

        if (m_status == InfectionStatus::InfectedSymptomatic &&
            m_daysSinceInfection == 7 && (rand() % 100) < 15) {
            hospitalize(currentDay);
        }

        if (m_daysSinceInfection >= m_recoveryPeriod) {
            float deathChance = m_vulnerability * 1.0f;
            if ((rand() % 10000) < static_cast<int>(deathChance * 100)) {
                die(currentDay);
            }
            else {
                recover(currentDay);
            }
        }
        break;
    }

    case InfectionStatus::Hospitalized: {
        m_daysSinceInfection = currentDay - m_dayInfected;
        if (m_daysSinceInfection >= m_recoveryPeriod + 7) {
            float deathChance = m_vulnerability * 2.5f;
            if ((rand() % 10000) < static_cast<int>(deathChance * 100)) {
                die(currentDay);
            }
            else {
                recover(currentDay);
            }
        }
        break;
    }

    default:
        break;
    }
}

void Person::updateImmunity(int currentDay) {
    if (m_hasImmunity && m_immunityExpirationDay > 0) {
        if (currentDay >= m_immunityExpirationDay) {
            m_hasImmunity = false;
            if (m_status == InfectionStatus::Immune) {
                m_status = InfectionStatus::Healthy;
            }
        }
    }
}

float Person::calculateAgeVulnerability() const {
    switch (m_ageGroup) {
    case AgeGroup::Infant: return 1.2f;
    case AgeGroup::Child: return 0.7f;
    case AgeGroup::YoungAdult: return 1.0f;
    case AgeGroup::Adult: return 1.3f;
    case AgeGroup::Elderly: return 2.5f;
    default: return 1.0f;
    }
}

void Person::addConnection(std::shared_ptr<Person> person, float strength) {
    // Используем find_if с захватом для поиска существующего соединения
    for (auto& [existing, _] : m_connections) {
        if (existing && existing->getId() == person->getId()) {
            return;
        }
    }
    m_connections.push_back({ person, strength });
}

void Person::removeConnection(int personId) {
    m_connections.erase(
        std::remove_if(m_connections.begin(), m_connections.end(),
            [personId](const auto& pair) { return pair.first && pair.first->getId() == personId; }),
        m_connections.end()
    );
}

const std::vector<std::pair<std::shared_ptr<Person>, float>>& Person::getConnections() const {
    return m_connections;
}

float Person::getInfectionProbability(float baseTransmissionRate) const {
    float probability = baseTransmissionRate;

    // Умножаем на уязвимость
    probability *= m_vulnerability;

    // Применяем модификатор защиты
    switch (m_protectionLevel) {
    case ProtectionLevel::VeryLow: probability *= 2.0f; break;
    case ProtectionLevel::Low: probability *= 1.5f; break;
    case ProtectionLevel::Medium: probability *= 1.0f; break;
    case ProtectionLevel::High: probability *= 0.5f; break;
    case ProtectionLevel::VeryHigh: probability *= 0.25f; break;
    }

    // Маска снижает передачу
    if (m_wearingMask) {
        probability *= 0.4f;
    }

    // Карантин значительно снижает контакты
    if (m_quarantined) {
        probability *= 0.2f;
    }

    // Социальная активность влияет на вероятность контакта
    probability *= m_socialActivity;

    // Ограничиваем вероятность до [0, 1]
    return (std::min)(probability, 1.0f);
}