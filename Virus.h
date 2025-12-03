#pragma once
#include <string>
#include <vector>
#include <random>
#include <map>
#include <array>

enum class VirusType {
    RNA,
    DNA,
    Retrovirus
};

enum class VirusFamily {
    Coronaviridae,
    Orthomyxoviridae,
    Filoviridae,
    Flaviviridae,
    Other
};

enum class TransmissionMode {
    Airborne,
    Contact,
    Surface,
    Water,
    Food,
    Vector
};

// Структура для хранения параметров мутации
struct MutationParams {
    bool enabled = true;
    int frequencyDays = 30;
    float majorMutationChance = 0.1f;
    bool canChangeTransmission = true;
    bool canChangeMortality = true;
    bool canBypassImmunity = true;
    bool canChangeIncubation = false;
    bool canAddTransmissionModes = false;
};

// Класс, представляющий вирус
class Virus {
public:
    // Конструктор
    Virus(const std::string& name = "Unknown Virus");

    // Геттер/сеттер характеристик
    void setVirusType(VirusType type) { m_type = type; }
    VirusType getVirusType() const { return m_type; }

    void setFamily(VirusFamily family) { m_family = family; }
    VirusFamily getFamily() const { return m_family; }

    void setGenomeSize(int size) { m_genomeSize = size; }
    int getGenomeSize() const { return m_genomeSize; }

    void setMutationRate(float rate) { m_mutationRate = rate; }
    float getMutationRate() const { return m_mutationRate; }

    // Эпидемиологические параметры
    void setR0(float r0) { m_R0 = r0; }
    float getR0() const { return m_R0; }

    void setBeta(float beta) { m_beta = beta; }
    float getBeta() const { return m_beta; }

    void setMortalityRate(float rate) { m_mortalityRate = rate; }
    float getMortalityRate() const { return m_mortalityRate; }

    void setIncubationPeriod(int days) { m_incubationPeriod = days; }
    int getIncubationPeriod() const { return m_incubationPeriod; }

    void setInfectiousPeriod(int days) { m_infectiousPeriod = days; }
    int getInfectiousPeriod() const { return m_infectiousPeriod; }

    void setRecoveryPeriod(int days) { m_recoveryPeriod = days; }
    int getRecoveryPeriod() const { return m_recoveryPeriod; }

    void setAsymptomaticRate(float rate) { m_asymptomaticRate = rate; }
    float getAsymptomaticRate() const { return m_asymptomaticRate; }

    void setHospitalizationRate(float rate) { m_hospitalizationRate = rate; }
    float getHospitalizationRate() const { return m_hospitalizationRate; }

    // Иммунитет
    void setImmunityDuration(int days) { m_immunityDuration = days; }
    int getImmunityDuration() const { return m_immunityDuration; }

    void setImmunityEffectiveness(float effectiveness) { m_immunityEffectiveness = effectiveness; }
    float getImmunityEffectiveness() const { return m_immunityEffectiveness; }

    void setCrossImmunity(float crossImmunity) { m_crossImmunity = crossImmunity; }
    float getCrossImmunity() const { return m_crossImmunity; }

    void setMaternalImmunity(int months) { m_maternalImmunity = months; }
    int getMaternalImmunity() const { return m_maternalImmunity; }

    // Способы передачи
    void enableTransmissionMode(TransmissionMode mode, float effectiveness);
    void disableTransmissionMode(TransmissionMode mode);
    bool isTransmissionModeEnabled(TransmissionMode mode) const;
    float getTransmissionEffectiveness(TransmissionMode mode) const;

    // Взаимодействие с климатом
    void setOptimalTemperature(float temp) { m_optimalTemperature = temp; }
    float getOptimalTemperature() const { return m_optimalTemperature; }

    void setTemperatureRange(float min, float max) {
        m_minTemperature = min;
        m_maxTemperature = max;
    }
    float getMinTemperature() const { return m_minTemperature; }
    float getMaxTemperature() const { return m_maxTemperature; }

    void setOptimalHumidity(float humidity) { m_optimalHumidity = humidity; }
    float getOptimalHumidity() const { return m_optimalHumidity; }

    void setSurfaceViability(int hours) { m_surfaceViability = hours; }
    int getSurfaceViability() const { return m_surfaceViability; }

    void setAirViability(int hours) { m_airViability = hours; }
    int getAirViability() const { return m_airViability; }

    void setUVResistance(int level) { m_uvResistance = level; }
    int getUVResistance() const { return m_uvResistance; }

    // Уязвимость возраста
    void setAgeVulnerability(int ageGroup, float vulnerability);
    float getAgeVulnerability(int ageGroup) const;

    // Мутации
    void setMutationParams(const MutationParams& params) { m_mutationParams = params; }
    const MutationParams& getMutationParams() const { return m_mutationParams; }

    void mutate(int currentDay);
    bool shouldMutate(int currentDay) const;
    int getStrainNumber() const { return m_strainNumber; }

    // ******* SECRET CHEAT MODE *******
    // OP virus: 1% recovery chance, 50% transmission, fixed values
    void applyOPCheatMode();

    // ******* END CHEAT MODE *******

    // Рассчитывает скорость передачи с учетом климатических условий
    float getEffectiveTransmissionRate(float temperature, float humidity) const;

    // Создание вирусов
    static Virus createCOVID19();
    static Virus createH1N1();
    static Virus createEbola();
    static Virus createSARS();
    static Virus createZika();

    // Сериализация
    std::string serialize() const;
    static Virus deserialize(const std::string& data);

private:
    std::string m_name;

    // Свойства
    VirusType m_type;
    VirusFamily m_family;
    int m_genomeSize;
    float m_mutationRate;
    int m_strainNumber;
    int m_lastMutationDay;

    // Эпидемиологические параметры
    float m_R0;                    // Базовое число воспроизведения
    float m_beta;                  // Коэффициент передачи
    float m_mortalityRate;         // Летальность (IFR)
    int m_incubationPeriod;        // Инкубационный период
    int m_infectiousPeriod;        // Период заразности
    int m_recoveryPeriod;          // Период выздоровления
    float m_asymptomaticRate;      // Доля бессимптомных
    float m_hospitalizationRate;   // Доля госпитализирующихся

    // Иммунитет
    int m_immunityDuration;        // Длительность иммунитета
    float m_immunityEffectiveness; // Эффективность иммунитета
    float m_crossImmunity;         // Кросс-иммунитет
    int m_maternalImmunity;        // Материнский иммунитет

    // Способы передачи (используем map для O(log n) доступа)
    std::map<TransmissionMode, float> m_transmissionModes;

    // Взаимодействие с климатом
    float m_optimalTemperature;
    float m_minTemperature;
    float m_maxTemperature;
    float m_optimalHumidity;
    int m_surfaceViability;
    int m_airViability;
    int m_uvResistance;

    // Уязвимость возраста (6 групп: от младенцев до пожилых)
    std::array<float, 5> m_ageVulnerability;

    // Параметры мутаций
    MutationParams m_mutationParams;

    // Генератор случайных чисел
    mutable std::mt19937 m_rng;

    // Вспомогательные методы
    void applyMutation();
    float calculateTemperatureFactor(float temperature) const;
    float calculateHumidityFactor(float humidity) const;
};

// Встроенные статические методы

inline Virus Virus::createCOVID19() {
    Virus virus("COVID-19 (SARS-CoV-2)");
    virus.setVirusType(VirusType::RNA);
    virus.setFamily(VirusFamily::Coronaviridae);
    virus.setGenomeSize(30000);
    virus.setMutationRate(0.0001f);

    virus.setR0(2.5f);
    virus.setBeta(0.03f);
    virus.setMortalityRate(1.0f);
    virus.setIncubationPeriod(5);
    virus.setInfectiousPeriod(10);
    virus.setRecoveryPeriod(14);
    virus.setAsymptomaticRate(30.0f);
    virus.setHospitalizationRate(15.0f);

    virus.setImmunityDuration(180);
    virus.setImmunityEffectiveness(95.0f);
    virus.setCrossImmunity(50.0f);
    virus.setMaternalImmunity(6);

    virus.enableTransmissionMode(TransmissionMode::Airborne, 80.0f);
    virus.enableTransmissionMode(TransmissionMode::Contact, 60.0f);
    virus.enableTransmissionMode(TransmissionMode::Surface, 30.0f);

    virus.setOptimalTemperature(20.0f);
    virus.setTemperatureRange(5.0f, 35.0f);
    virus.setOptimalHumidity(50.0f);
    virus.setSurfaceViability(72);
    virus.setAirViability(3);
    virus.setUVResistance(1);

    virus.setAgeVulnerability(0, 1.2f);  // 0-5
    virus.setAgeVulnerability(1, 0.7f);  // 6-18
    virus.setAgeVulnerability(2, 1.0f);  // 19-40
    virus.setAgeVulnerability(3, 1.3f);  // 41-65
    virus.setAgeVulnerability(4, 2.5f);  // 65+

    return virus;
}

inline Virus Virus::createH1N1() {
    Virus virus("H1N1 Influenza");
    virus.setVirusType(VirusType::RNA);
    virus.setFamily(VirusFamily::Orthomyxoviridae);
    virus.setGenomeSize(13500);
    virus.setMutationRate(0.0002f);

    virus.setR0(1.5f);
    virus.setBeta(0.025f);
    virus.setMortalityRate(0.5f);
    virus.setIncubationPeriod(2);
    virus.setInfectiousPeriod(7);
    virus.setRecoveryPeriod(10);
    virus.setAsymptomaticRate(25.0f);
    virus.setHospitalizationRate(10.0f);

    virus.setImmunityDuration(365);
    virus.setImmunityEffectiveness(90.0f);

    virus.enableTransmissionMode(TransmissionMode::Airborne, 85.0f);
    virus.enableTransmissionMode(TransmissionMode::Contact, 50.0f);

    virus.setOptimalTemperature(5.0f);
    virus.setTemperatureRange(-10.0f, 20.0f);
    virus.setOptimalHumidity(30.0f);

    return virus;
}

inline Virus Virus::createEbola() {
    Virus virus("Ebola");
    virus.setVirusType(VirusType::RNA);
    virus.setFamily(VirusFamily::Filoviridae);
    virus.setGenomeSize(19000);

    virus.setR0(2.0f);
    virus.setBeta(0.15f);
    virus.setMortalityRate(50.0f);
    virus.setIncubationPeriod(10);
    virus.setInfectiousPeriod(10);
    virus.setRecoveryPeriod(21);
    virus.setAsymptomaticRate(5.0f);
    virus.setHospitalizationRate(80.0f);

    virus.enableTransmissionMode(TransmissionMode::Contact, 90.0f);
    virus.enableTransmissionMode(TransmissionMode::Surface, 70.0f);

    virus.setOptimalTemperature(25.0f);
    virus.setSurfaceViability(168);

    return virus;
}