#pragma once
#include <vector>
#include <memory>
#include <string>
#include <ctime>

// Перечисления для различных состояний
enum class InfectionStatus {
    Healthy,          // Здоровый
    Exposed,          // Подвергся воздействию (инкубационный период)
    InfectedAsymptomatic, // Инфицирован без симптомов
    InfectedSymptomatic,  // Инфицирован с симптомами
    Hospitalized,     // Госпитализирован
    Critical,         // В критическом состоянии
    Recovered,        // Выздоровел
    Immune,           // Имеет иммунитет
    Dead              // Умер
};

enum class ProtectionLevel {
    VeryLow = -2,     // Без защиты, плохая гигиена
    Low = -1,         // Минимальная защита
    Medium = 0,       // Средняя осторожность
    High = 1,         // Медработники
    VeryHigh = 2      // Ученые, специалисты
};

enum class AgeGroup {
    Infant,           // 0-5 лет
    Child,            // 6-18 лет
    YoungAdult,       // 19-40 лет
    Adult,            // 41-65 лет
    Elderly           // 65+ лет
};

// Класс, представляющий человека в симуляции
class Person {
public:
    // Конструктор
    Person(int id, float x, float y, AgeGroup age, ProtectionLevel protection);

    // Основные свойства
    int getId() const { return m_id; }
    float getX() const { return m_x; }
    float getY() const { return m_y; }
    InfectionStatus getStatus() const { return m_status; }
    AgeGroup getAgeGroup() const { return m_ageGroup; }
    ProtectionLevel getProtectionLevel() const { return m_protectionLevel; }

    // Методы для управления положением
    void setPosition(float x, float y);
    void move(float deltaX, float deltaY);

    // Методы для управления инфекцией
    void expose(int currentDay);
    void infect(int currentDay, bool symptomatic);
    void hospitalize(int currentDay);
    void recover(int currentDay);
    void die(int currentDay);
    void gainImmunity(int durationDays);

    // Проверки состояния
    bool isHealthy() const { return m_status == InfectionStatus::Healthy; }
    bool isInfected() const;
    bool isContagious() const;
    bool canBeInfected() const;

    // Обновление состояния (вызывается каждый симуляционный день)
    void update(int currentDay);

    // Связи между людьми (граф)
    void addConnection(std::shared_ptr<Person> person, float strength);
    void removeConnection(int personId);
    const std::vector<std::pair<std::shared_ptr<Person>, float>>& getConnections() const;

    // Вероятность заражения с учетом всех факторов
    float getInfectionProbability(float baseTransmissionRate) const;

    // Характеристики для расчетов
    float getVulnerability() const { return m_vulnerability; }
    void setVulnerability(float vulnerability) { m_vulnerability = vulnerability; }

    int getDaysSinceInfection() const { return m_daysSinceInfection; }
    int getDaysSinceExposure() const { return m_daysSinceExposure; }
    int getIncubationPeriod() const { return m_incubationPeriod; }

    // Свойства для визуализации
    bool isWearingMask() const { return m_wearingMask; }
    void setWearingMask(bool wearing) { m_wearingMask = wearing; }

    bool isQuarantined() const { return m_quarantined; }
    void setQuarantined(bool quarantined) { m_quarantined = quarantined; }

    // Движение и социальная активность
    float getSocialActivity() const { return m_socialActivity; }
    void setSocialActivity(float activity) { m_socialActivity = activity; }

    // Статистика
    int getContactsToday() const { return m_contactsToday; }
    void resetDailyContacts() { m_contactsToday = 0; }
    void incrementContacts() { m_contactsToday++; }

private:
    // Идентификатор
    int m_id;

    // Позиция на карте
    float m_x, m_y;

    // Статус инфекции
    InfectionStatus m_status;

    // Демографические данные
    AgeGroup m_ageGroup;
    int m_age; // Точный возраст

    // Уровень защиты и поведение
    ProtectionLevel m_protectionLevel;
    bool m_wearingMask;
    bool m_quarantined;
    float m_socialActivity; // 0.0 - 1.0

    // Параметры инфекции
    int m_dayInfected;
    int m_dayExposed;
    int m_daysSinceInfection;
    int m_daysSinceExposure;
    int m_incubationPeriod;
    int m_infectiousPeriod;
    int m_recoveryPeriod;

    // Уязвимость (зависит от возраста и здоровья)
    float m_vulnerability;

    // Иммунитет
    bool m_hasImmunity;
    int m_immunityExpirationDay;

    // Граф связей (другие люди и сила связи)
    std::vector<std::pair<std::shared_ptr<Person>, float>> m_connections;

    // Ежедневная статистика
    int m_contactsToday;

    // Дополнительные факторы
    bool m_healthWorker;
    bool m_essentialWorker;
    int m_householdSize;

    // Вспомогательные методы
    void updateInfectionProgression(int currentDay);
    void updateImmunity(int currentDay);
    float calculateAgeVulnerability() const;
};

// Inline реализации простых методов
inline bool Person::isInfected() const {
    return m_status == InfectionStatus::Exposed ||
        m_status == InfectionStatus::InfectedAsymptomatic ||
        m_status == InfectionStatus::InfectedSymptomatic ||
        m_status == InfectionStatus::Hospitalized ||
        m_status == InfectionStatus::Critical;
}

inline bool Person::isContagious() const {
    return m_status == InfectionStatus::InfectedAsymptomatic ||
        m_status == InfectionStatus::InfectedSymptomatic ||
        m_status == InfectionStatus::Hospitalized;
}

inline bool Person::canBeInfected() const {
    return m_status == InfectionStatus::Healthy && !m_hasImmunity;
}