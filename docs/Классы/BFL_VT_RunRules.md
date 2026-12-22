---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/session
  - system/treatment
---

# BFL_VT_RunRules

Проверяет состояние прохождения и определяет переходы между визитами, днями и финалами.

**В рабочей лавке.** Очередь хранит FVTVisitQueue, видение выбирает FVTVisionRules, итог определяет VTResolveEnding из VTEndingRules.h. UVTRunSession сохраняет результат до CreateNewRun. При Благодати 15 приоритет имеет «Отрешение». В остальных случаях после третьего дня пороги составляют 3 и 6 успешных визитов. Счётчик CuredPatients учитывает только полностью вылеченных пациентов при завершении визита. T1 и T3 учитываются отдельно.

## Сценарий работы

[[03 Игровые системы#Meta — развитие прохождения|Meta]] · Правила прохождения связывают дневные ресурсы, посещения и условия завершения демо.

Когда лечебный результат готов, ApplyExperimentResult переносит его в копию RunState: учитывает расход колбы, очистку гнезда и исход для пациента. ValidateRunState проверяет, допустима ли такая копия перед фиксацией.

При завершении визита и дня сессия обращается к IsVisitSuccessful, SelectNightmareTier и SelectEnding. Библиотека возвращает решения по переданным данным; текущий State записывает сессия.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `BlueprintFunctionLibrary` |
| План размещения ассета | `Content/VT/Gameplay/Functions/BFL_VT_RunRules.uasset` |
| Кто создаёт и хранит объект | Экземпляр не создаётся; библиотеку вызывает Session или тестовый Actor. |
| Жизненный цикл | Экземпляра нет; функции вызываются по мере необходимости. |
| Раздел | [[Разделы/03. Прохождение, дни и ресурсы\|Прохождение, дни и ресурсы]] |

## Методы и функции

[[Классы/BFL_VT_RunRules#BFL_VT_RunRules.ValidateRunState|ValidateRunState]] · [[Классы/BFL_VT_RunRules#BFL_VT_RunRules.IsVisitSuccessful|IsVisitSuccessful]] · [[Классы/BFL_VT_RunRules#BFL_VT_RunRules.SelectNightmareTier|SelectNightmareTier]] · [[Классы/BFL_VT_RunRules#BFL_VT_RunRules.SelectEnding|SelectEnding]] · [[Классы/BFL_VT_RunRules#BFL_VT_RunRules.ApplyExperimentResult|ApplyExperimentResult]]

### BFL_VT_RunRules.ValidateRunState

`State: ST_VT_RunState, Catalog: BP_VT_ContentCatalog, Rules: BP_VT_RulesProfile → Validation` · Pure

Инварианты состояния и ссылок. Для NotStarted допустимо пустое состояние без активного визита; требования дней 1..3 и заполненной книги применяются только к запущенному прохождению.

### BFL_VT_RunRules.IsVisitSuccessful

`Visit: ST_VT_VisitState, Rules: BP_VT_RulesProfile → bSuccess: Boolean` · Pure

Все условия разрешены и Мизва 3..4 по профилю.

### BFL_VT_RunRules.SelectNightmareTier

`Grace: Integer, Rules: BP_VT_RulesProfile → Tier: E_VT_NightmareTier` · Pure

Определяет тип Кошмара по Благодати перед сном. В профиле демо значения 0–3 дают Образ, 4–7 дают Принцип, 8–14 дают Операцию. Снижение Благодати во сне происходит после выбора.

### BFL_VT_RunRules.SelectEnding

`State: ST_VT_RunState, Rules: BP_VT_RulesProfile → Ending: E_VT_Ending` · Pure

При достижении предела Благодати возвращает Отрешение. Для обычного завершения демо учитывает число успешно законченных лечебных визитов. Гости исключены из подсчёта.

### BFL_VT_RunRules.ApplyExperimentResult

`Before: ST_VT_RunState, Request: ST_VT_ExperimentRequest, Result: ST_VT_ExperimentResult, Rules: BP_VT_RulesProfile → Candidate: ST_VT_RunState` · Pure

Зафиксировать результат и расход одной колбы. Стоимость и купон уже учтены при нагреве. При полном успехе среднего или сильного состава Благодать снижается на 1 один раз за опыт, минимум до 0. Частичный успех, малая проба и остальные исходы возврата не дают.

**Результат.** `Candidate` объединяет новое состояние пациента, затраты и последствия для прохождения. До успешного `CommitState` игрок продолжает видеть прежнее состояние.

**Пограничный случай.** Если один опыт приводит к потере пациента и Отрешению, в состоянии учитываются оба последствия, а интерфейс открывает финал.

## Связанные карточки

[[Классы/BP_VT_GameSession|BP_VT_GameSession]], [[Классы/BP_VT_RulesProfile|BP_VT_RulesProfile]], [[Классы/BFL_VT_Treatment|BFL_VT_Treatment]].
