---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/treatment
---

# BFL_VT_Treatment

Рассчитывает реакцию пациента и прогноз для готовой колбы.

## Сценарий работы

[[03 Игровые системы#Core — исследование и лечение пациента|Core]] · Расчёт реакции на конкретное сочетание цели, веществ и огня.

Для выбранной болезни комбинаторная система передаёт ResolveCondition её определение, прежний прогресс, подготовку и Мизву. Библиотека рассчитывает новое состояние копии пациента и возвращает полезный, нейтральный или вредный исход.

Для пробы используются функции прогноза; изменения пациента не применяются. После ResolveQuery функция CalculateExperiment оформляет исход и полезные вещества. Запись результата в прохождение остаётся задачей сессии.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `BlueprintFunctionLibrary` |
| План размещения ассета | `Content/VT/Gameplay/Functions/BFL_VT_Treatment.uasset` |
| Кто создаёт и хранит объект | Экземпляр не создаётся; библиотеку вызывает Session или тестовый Actor. |
| Жизненный цикл | Нет экземпляров, полей или делегатов; функции Pure, без побочных эффектов. |
| Раздел | [[Разделы/06. Система лечения, последствий и вероятностей\|Система лечения, последствий и вероятностей]] |

## Методы и функции

[[Классы/BFL_VT_Treatment#BFL_VT_Treatment.ValidateExperiment|ValidateExperiment]] · [[Классы/BFL_VT_Treatment#BFL_VT_Treatment.CheckMizvaGate|CheckMizvaGate]] · [[Классы/BFL_VT_Treatment#BFL_VT_Treatment.ResolveCondition|ResolveCondition]] · [[Классы/BFL_VT_Treatment#BFL_VT_Treatment.ResolveMizva|ResolveMizva]] · [[Классы/BFL_VT_Treatment#BFL_VT_Treatment.ForecastCondition|ForecastCondition]] · [[Классы/BFL_VT_Treatment#BFL_VT_Treatment.ForecastMizva|ForecastMizva]] · [[Классы/BFL_VT_Treatment#BFL_VT_Treatment.NormalizeSubstances|NormalizeSubstances]] · [[Классы/BFL_VT_Treatment#BFL_VT_Treatment.CalculateExperiment|CalculateExperiment]]

### BFL_VT_Treatment.ValidateExperiment

`State: ST_VT_RunState, Request: ST_VT_ExperimentRequest, Catalog: BP_VT_ContentCatalog, Rules: BP_VT_RulesProfile → Validation` · Pure

Проверить поля Request и состояние до затрат; защиту от повторного RequestId дополнительно выполняет Session по своему ProcessedRequestIds.

### BFL_VT_Treatment.CheckMizvaGate

`Mizva: Integer, Substances: Array<E_VT_Substance> → bBlocked: Boolean, MizvaDelta: Integer` · Pure

Возвращает признак блокировки воздействия на болезнь и изменение Мизвы. При 5 воздействие блокируется с дельтой 0. При 1 блокируется любой состав с дельтой −1. При 2 такая блокировка действует для состава с Hg или Sb. При 0 пациент уже потерян, запрос на лечение отклоняется до затрат.

### BFL_VT_Treatment.ResolveCondition

`Definition: ST_VT_ConditionRow, Before: ST_VT_ConditionState, Draft: ST_VT_ExperimentDraft, Mizva: Integer, bForecast: Boolean → Result: ST_VT_ConditionResult` · Pure

Рассчитывает глубину обычных операций и однократное действие Hg для выбранной болезни. При вреде Мизва снижается на 1.

**Вход.** `Definition` задаёт правило болезни, `Before` — её место и накопленный прогресс, `Draft` — подготовку опыта, `Mizva` — значение до воздействия. Для прогноза передайте `bForecast = true`.

**Результат.** Возвращает результат расчёта на копии. При вредном исходе новые улучшения отклоняются, прежний прогресс сохраняется. Расход и фиксация выполняются сессией в составе команды опыта.

### BFL_VT_Treatment.ResolveMizva

`Substances: Array<E_VT_Substance>, Fire: E_VT_FireLevel, Mizva: Integer → Result: ST_VT_MizvaResult` · Pure

Напрямую изменить Мизву.

### BFL_VT_Treatment.ForecastCondition

`Definition: ST_VT_ConditionRow, Before: ST_VT_ConditionState, Draft: ST_VT_ExperimentDraft, Mizva: Integer → Forecast: E_VT_Forecast` · Pure

ResolveCondition с bForecast=true; отбросить изменения.

### BFL_VT_Treatment.ForecastMizva

`Substances: Array<E_VT_Substance>, Mizva: Integer → Forecast: E_VT_Forecast` · Pure

Прогноз среднего воздействия.

### BFL_VT_Treatment.NormalizeSubstances

`Input: Array<E_VT_Substance> → Ordered: Array<E_VT_Substance>` · Pure

Совместимость прежних вызовов: только перенаправление в [[Классы/BFL_VT_Alchemy#BFL_VT_Alchemy.NormalizeSubstances|BFL_VT_Alchemy.NormalizeSubstances]]; новая подготовка обращается к Alchemy напрямую.

### BFL_VT_Treatment.CalculateExperiment

`State: ST_VT_RunState, Request: ST_VT_ExperimentRequest, Response: ST_VT_TreatmentResponse, Rules: BP_VT_RulesProfile → Result: ST_VT_ExperimentResult` · Pure

После успешного ResolveQuery оформить результат и полезные вещества. При полном успехе среднего или сильного состава Благодать снижается на 1 один раз за опыт, минимум до 0. Частичный успех, малая проба и остальные исходы возврата не дают. Не повторять расчёт реакции и начисления за нагрев.

**Вход.** Передавайте `Response` принятого расчёта для того же состояния и запроса.

**Пример.** Средний нагрев при 13 Благодати сразу даёт 15 и Отрешение. При 12 он даёт 14, после полного успеха остаётся 13, иначе 14. [[Разделы/06. Система лечения, последствий и вероятностей|Расчёт цены]].

## Связанные карточки

[[Классы/BFL_VT_Combinatorics|BFL_VT_Combinatorics]], [[Классы/BFL_VT_Alchemy|BFL_VT_Alchemy]], [[Классы/BP_VT_GameSession|BP_VT_GameSession]], [[Классы/BFL_VT_RunRules|BFL_VT_RunRules]].
