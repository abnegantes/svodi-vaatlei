---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/treatment
  - system/combinatorics
---

# BP_VT_ArchitectureTest

Проверяет расчёты и переходы сессии на тестовой карте.

## Сценарий работы

На отдельной проверочной карте разработчик запускает RunAllChecks. Actor последовательно проверяет лечебные примеры, переходы сессии и отсутствие скрытых данных в PlayerView, собирая ошибки в Failures.

RunCombinationCases сравнивает расчёты с ожидаемыми полями таблицы случаев и отдельно запускает многошаговые примеры. Это план тестов будущей реализации в Unreal; успешные проверки JavaScript-модели не означают, что этот Actor уже исполнен.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `Actor` |
| План размещения ассета | `Content/VT/Tests/Blueprints/BP_VT_ArchitectureTest.uasset` |
| Кто создаёт и хранит объект | Размещается на карте. ArchitectureTest — только карта проверки. |
| Жизненный цикл | Не ставить на игровую карту; не включать debug-команды в пользовательский UI. |
| Раздел | [[Разделы/12. Сценарии, развилки и проверки\|Сценарии, развилки и проверки]] |

## Собственные поля

### BP_VT_ArchitectureTest.Catalog

`BP_VT_ContentCatalog Object Reference` — Тестовый каталог.

### BP_VT_ArchitectureTest.Rules

`BP_VT_RulesProfile Object Reference` — DemoV1.

### BP_VT_ArchitectureTest.Failures

`Array<Text>` — Ошибки текущего прогона.

## Методы и функции

[[Классы/BP_VT_ArchitectureTest#BP_VT_ArchitectureTest.RunAllChecks|RunAllChecks]] · [[Классы/BP_VT_ArchitectureTest#BP_VT_ArchitectureTest.CheckTreatmentVectors|CheckTreatmentVectors]] · [[Классы/BP_VT_ArchitectureTest#BP_VT_ArchitectureTest.CheckSessionTransitions|CheckSessionTransitions]] · [[Классы/BP_VT_ArchitectureTest#BP_VT_ArchitectureTest.CheckPlayerProjection|CheckPlayerProjection]] · [[Классы/BP_VT_ArchitectureTest#BP_VT_ArchitectureTest.RunCombinationCases|RunCombinationCases]]

### BP_VT_ArchitectureTest.RunAllChecks

`() → bPassed: Boolean`

Call In Editor либо BeginPlay тестовой карты; CheckTreatmentVectors, CheckSessionTransitions, CheckPlayerProjection и RunCombinationCases; собрать Failures.

**Вызов.** Разработчик через Call In Editor либо BeginPlay тестовой карты.

### BP_VT_ArchitectureTest.CheckTreatmentVectors

`() → void`

Сравнить контрольные примеры из раздела 12; отдельный вызов RunCombinationCases проверяет полный снимок.

**Вызов.** RunAllChecks на тестовой карте.

### BP_VT_ArchitectureTest.CheckSessionTransitions

`() → void`

Порядок посетителей, повторные команды, конец дня, отсутствие сохранений и чистая новая игра.

**Вызов.** RunAllChecks на тестовой карте.

### BP_VT_ArchitectureTest.CheckPlayerProjection

`() → void`

Проверить отсутствие скрытых данных в View.

**Вызов.** RunAllChecks на тестовой карте.

### BP_VT_ArchitectureTest.RunCombinationCases

`() → Errors: Array<Text>`

Тестовая карта: перечислить строки DT_VT_CombinationCases, собрать запрос, получить ответ, сравнить все Expected-поля; отдельно запустить многошаговые векторы.

**Вызов.** RunAllChecks на тестовой карте.

## Связанные карточки

[[Классы/BP_VT_GameSession|BP_VT_GameSession]], [[Классы/BP_VT_ContentCatalog|BP_VT_ContentCatalog]], [[Классы/BFL_VT_Combinatorics|BFL_VT_Combinatorics]], [[Классы/BFL_VT_Presentation|BFL_VT_Presentation]].
