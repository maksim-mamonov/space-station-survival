#include "events/game_events.hpp"
#include <algorithm>
#include <format>

namespace space_station
{

    namespace
    {

        void DamageModule(const GameContext& context, BaseModule& module, int damage)
        {
            module.TakeDamage(damage);
            context.journal.Danger(module.IsDestroyed()
                    ? std::format("Отсек «{}» разрушен.", module.GetName())
                    : std::format("Отсек «{}»: −{}% прочности.", module.GetName(), damage));
        }

        // Плохие и хорошие события отличаются только признаком
        class BadEvent : public GameEvent
        {
        public:
            [[nodiscard]] bool IsBad() const final
            {
                return true;
            }
        };

        class GoodEvent : public GameEvent
        {
        public:
            [[nodiscard]] bool IsBad() const final
            {
                return false;
            }
        };

        // Метеоритный дождь: урон двум отсекам
        class MeteorShower final : public BadEvent
        {
        public:
            [[nodiscard]] int GetWeight() const override
            {
                return 20;
            }

            [[nodiscard]] bool CanHappen(const SpaceStation& station) const override
            {
                return station.GetIntactModules().size() >= 2;
            }

            void Apply(const GameContext& context) const override
            {
                context.journal.Danger("Метеоритный дождь!");
                std::vector<BaseModule*> targets = context.station.GetIntactModules();
                BaseModule* const first = context.random.Pick(targets);
                std::erase(targets, first);
                DamageModule(context, *first, context.random.Next(18, 35));

                BaseModule* const second = context.random.Pick(targets);
                DamageModule(context, *second, context.random.Next(10, 25));
            }
        };

        // Взрыв в отсеке: урон отсеку, а кто-то из экипажа ранен
        class Explosion final : public BadEvent
        {
        public:
            [[nodiscard]] int GetWeight() const override
            {
                return 16;
            }

            [[nodiscard]] bool CanHappen(const SpaceStation& station) const override
            {
                return !station.IsLost() && station.CountAlive() > 0;
            }

            void Apply(const GameContext& context) const override
            {
                BaseModule& module = *context.random.Pick(context.station.GetIntactModules());
                context.journal.Danger(std::format("Взрыв в отсеке «{}»!", module.GetName()));
                DamageModule(context, module, context.random.Next(20, 40));

                // Пострадал тот, кто там работает; если отсек пуст — случайный член экипажа
                std::vector<Survivor*> alive = context.station.GetAlive();
                std::vector<Survivor*> nearby{};
                std::ranges::copy_if(alive, std::back_inserter(nearby), [&](const Survivor* survivor) {
                    const auto* const work = std::get_if<WorkIn>(&survivor->GetAssignment());
                    return work != nullptr && work->module == &module;
                });

                Survivor& victim = *context.random.Pick(nearby.empty() ? alive : nearby);
                victim.Wound(context.random.Next(25, 55));
                context.journal.Danger(
                    victim.GetName() + (victim.IsAlive() ? ": ранение." : ": гибель при взрыве."));
            }
        };

        // Вспышка болезни: заболевшему нужен медотсек. Здоровый врач замечает её раньше.
        class Illness final : public BadEvent
        {
        public:
            [[nodiscard]] int GetWeight() const override
            {
                return 14;
            }

            [[nodiscard]] bool CanHappen(const SpaceStation& station) const override
            {
                return std::ranges::any_of(station.GetCrew(), &Survivor::IsHealthy);
            }

            void Apply(const GameContext& context) const override
            {
                int damage = context.random.Next(20, 40);
                if (context.station.HasSkilled(Profession::eDoctor))
                {
                    damage /= 2;
                }

                std::vector<Survivor*> healthy = context.station.GetAlive();
                std::erase_if(healthy, [](const Survivor* survivor) { return !survivor->IsHealthy(); });
                Survivor& victim = *context.random.Pick(healthy);
                victim.Wound(damage);
                context.journal.Danger(victim.GetName()
                    + (victim.IsAlive() ? ": болезнь, нужно лечение в медотсеке." : ": смерть от болезни."));
            }
        };

        class OxygenLeak final : public BadEvent
        {
        public:
            [[nodiscard]] int GetWeight() const override
            {
                return 16;
            }

            [[nodiscard]] bool CanHappen(const SpaceStation& station) const override
            {
                return station.GetStock().oxygen > 0;
            }

            void Apply(const GameContext& context) const override
            {
                const Supplies lost = context.station.TakeUpTo({ .oxygen = context.random.Next(4, 9) });
                context.journal.Danger(std::format("Утечка! Потеряно: {}.", lost.ToString()));
            }
        };

        // Солнечная вспышка разряжает накопители
        class SolarFlare final : public BadEvent
        {
        public:
            [[nodiscard]] int GetWeight() const override
            {
                return 14;
            }

            [[nodiscard]] bool CanHappen(const SpaceStation& station) const override
            {
                return station.GetStock().energy > 0;
            }

            void Apply(const GameContext& context) const override
            {
                const Supplies lost = context.station.TakeUpTo({ .energy = context.random.Next(3, 7) });
                context.journal.Warning(
                    std::format("Солнечная вспышка, накопители разряжены: {}.", lost.ToString()));
            }
        };

        // К станции прибило контейнер с припасами
        class DriftingCache final : public GoodEvent
        {
        public:
            [[nodiscard]] int GetWeight() const override
            {
                return 18;
            }

            void Apply(const GameContext& context) const override
            {
                // В фигурных скобках порядок вычислений слева направо гарантирован
                const Supplies found{
                    .oxygen = context.random.Next(0, 5),
                    .food = context.random.Next(2, 6),
                    .parts = context.random.Next(0, 3),
                    .medicine = context.random.Next(0, 1),
                };
                context.station.Receive(found);
                context.journal.Good(std::format("К станции прибило контейнер: {}.", found.ToString()));
            }
        };

        // Спокойная ночь: экипаж восстанавливает силы
        class QuietNight final : public GoodEvent
        {
        private:
            static constexpr int HEAL_AMOUNT = 5;

        public:
            [[nodiscard]] int GetWeight() const override
            {
                return 16;
            }

            void Apply(const GameContext& context) const override
            {
                for (Survivor* const survivor : context.station.GetAlive())
                {
                    survivor->Heal(HEAL_AMOUNT);
                }
                context.journal.Good(
                    std::format("Спокойная ночь, экипаж отдохнул: +{} здоровья каждому.", HEAL_AMOUNT));
            }
        };

        // Собирает список из перечисленных типов
        template <typename... Events>
        std::vector<std::unique_ptr<const GameEvent>> MakeEvents()
        {
            std::vector<std::unique_ptr<const GameEvent>> events{};
            (events.push_back(std::make_unique<const Events>()), ...);
            return events;
        }

    } // namespace

    const std::vector<std::unique_ptr<const GameEvent>>& AllEvents()
    {
        static const auto events
            = MakeEvents<MeteorShower, Explosion, Illness, OxygenLeak, SolarFlare, DriftingCache, QuietNight>();
        return events;
    }

} // namespace space_station
