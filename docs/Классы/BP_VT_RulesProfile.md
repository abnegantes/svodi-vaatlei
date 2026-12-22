---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/content
  - system/treatment
---

# BP_VT_RulesProfile

Задаёт цены, лимиты и пороги демо в общем профиле правил.

## Сценарий работы

[[03 Игровые системы#Meta — развитие прохождения|Meta]] · Правила прохождения связывают дневные ресурсы, посещения и условия завершения демо.

При настройке демо разработчик заполняет ассет DA_VT_Rules_DemoV1: цены огней, предел Благодати, параметры заземления, сна и открытия знаний. GameInstance передаёт этот профиль сессии.

Расчётные библиотеки читают значения одного выбранного профиля. Например, здесь заданы цены нагрева и возврат за полный успех. Во время прохождения ассет не изменяется; изменение правил требует согласованной версии профиля.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `PrimaryDataAsset` |
| План размещения ассета | `Content/VT/Data/Rules/BP_VT_RulesProfile.uasset` |
| Кто создаёт и хранит объект | Ассет DA_VT_Rules_DemoV1; GameInstance удерживает ссылку, во время игры только чтение. |
| Жизненный цикл | Asset в Content; не изменяется во время игры. Изменение правил требует нового ProfileId/версии текущего запуска. |
| Раздел | [[Разделы/02. Контент, структуры и идентификаторы\|Контент, структуры и идентификаторы]] |

Место в общей схеме: [[Разделы/01. Устройство проекта#Как связаны основные сущности|взаимодействия]], [[Разделы/01. Устройство проекта#Создание объектов и время жизни|создание и время жизни]].

## Собственные поля

### BP_VT_RulesProfile.ProfileId

`Name` — DemoV1.

### BP_VT_RulesProfile.ContentVersion

`Integer` — 1.

### BP_VT_RulesProfile.MaxDay

`Integer` — 3.

### BP_VT_RulesProfile.GraceLimit

`Integer` — 15.

### BP_VT_RulesProfile.SmallCost

`Integer` — 1.

### BP_VT_RulesProfile.MediumCost

`Integer` — 2.

### BP_VT_RulesProfile.StrongCost

`Integer` — 3.

### BP_VT_RulesProfile.ProbeResidueReward

`Integer` — 1.

### BP_VT_RulesProfile.GroundingReduction

`Integer` — 2.

### BP_VT_RulesProfile.GroundingLimits

`Array<Integer>` — [1,2,2]; индекс DayIndex−1.

### BP_VT_RulesProfile.SleepReduction

`Integer` — 4.

### BP_VT_RulesProfile.bPatientLossIrreversible

`Boolean` — true; подтверждённое правило демо, не переключать во время прохождения.

### BP_VT_RulesProfile.bRequireStableMizvaForVisitSuccess

`Boolean` — true; подтверждённое правило демо, не переключать во время прохождения.

### BP_VT_RulesProfile.bSkipReturnAfterPatientLoss

`Boolean` — true; подтверждённое правило демо, не переключать во время прохождения.

### BP_VT_RulesProfile.bNightmareAfterFinalDay

`Boolean` — false; в день 3 отдых сразу открывает финал без подношений.

### BP_VT_RulesProfile.NightmareImageMax

`Integer` — 3.

### BP_VT_RulesProfile.NightmarePrincipleMax

`Integer` — 7.

### BP_VT_RulesProfile.SubstanceInfoSuccesses

`Integer` — 1; общие сведения о веществе.

### BP_VT_RulesProfile.SubstanceDescriptionSuccesses

`Integer` — 3; описание вещества.

### BP_VT_RulesProfile.HarmMizvaLoss

`Integer` — 1; один общий штраф за вредный опыт, без сложения штрафов.

### BP_VT_RulesProfile.SuccessDiscount

`Integer` — 1. Возврат после полного успеха Medium/Strong. При нагреве порог проверяется без вычета возврата.

## Связанные карточки

[[Классы/BP_VT_GameInstance|BP_VT_GameInstance]], [[Классы/BP_VT_GameSession|BP_VT_GameSession]], [[Классы/BFL_VT_Treatment|BFL_VT_Treatment]], [[Классы/BFL_VT_RunRules|BFL_VT_RunRules]].
