---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/alchemy
---

# BFL_VT_Alchemy

Проверяет выбранные вещества и формирует нормализованное описание смеси для опыта.

## Сценарий работы

[[03 Игровые системы#Core — исследование и лечение пациента|Core]] · Подготовка состава и исполнение выбранного опыта.

После проверки запроса опыта Session передаёт подготовку и список доступных веществ в PrepareMixture. Библиотека проверяет состав, убирает повторы и приводит компоненты к каноническому порядку.

Из состава получаются MixtureMask и CompoundKey. Готовая копия смеси используется для лечебного запроса; выбор порядка кликов не меняет формулу. На этом этапе ресурсы не списываются и пациент не изменяется.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `BlueprintFunctionLibrary` |
| План размещения ассета | `Content/VT/Gameplay/Functions/BFL_VT_Alchemy.uasset` |
| Кто создаёт и хранит объект | Экземпляр не создаётся; библиотеку вызывает Session или тестовый Actor. |
| Жизненный цикл | Чистые функции; экземпляры и изменяемое состояние отсутствуют. |
| Раздел | [[Разделы/05. Система приготовления смесей и проб\|Система приготовления смесей и проб]] |

[[Разделы/14. Идентификаторы и защита от повторов|Идентификаторы и защита от повторов]]: RunId, RequestId, Revision, ключи данных и порядок фиксации одного опыта.

## Методы и функции

[[Классы/BFL_VT_Alchemy#BFL_VT_Alchemy.NormalizeSubstances|NormalizeSubstances]] · [[Классы/BFL_VT_Alchemy#BFL_VT_Alchemy.MakeMixtureMask|MakeMixtureMask]] · [[Классы/BFL_VT_Alchemy#BFL_VT_Alchemy.MakeCompoundKey|MakeCompoundKey]] · [[Классы/BFL_VT_Alchemy#BFL_VT_Alchemy.GetUnlockedSubstances|GetUnlockedSubstances]] · [[Классы/BFL_VT_Alchemy#BFL_VT_Alchemy.PrepareMixture|PrepareMixture]]

### BFL_VT_Alchemy.NormalizeSubstances

`Input: Array<E_VT_Substance> → Ordered: Array<E_VT_Substance>` · Pure

Удаляет повторы и возвращает вещества в порядке Sb, Sal, Orp, Hg, S.

### BFL_VT_Alchemy.MakeMixtureMask

`Substances: Array<E_VT_Substance> → Mask: Integer` · Pure

Объединяет веса веществ побитовым OR. Веса Sb, Sal, Orp, Hg и S равны 1, 2, 4, 8 и 16 соответственно и закреплены независимо от порядка перечисления.

### BFL_VT_Alchemy.MakeCompoundKey

`Substances: Array<E_VT_Substance> → CompoundKey: Name` · Pure

Возвращает имя состава из префикса CMP_ и двузначной десятичной маски. Например, Sal + Orp даёт CMP_06 при любом огне.

### BFL_VT_Alchemy.GetUnlockedSubstances

`DayIndex: Integer, Rows: Array<ST_VT_SubstanceRow> → Unlocked: Array<E_VT_Substance>` · Pure

Выбирает из Rows вещества, у которых UnlockDay ≤ DayIndex, удаляет повторы и возвращает результат в каноническом порядке. Сессия добавляет Hg после L1 даже в первый день и исключает Sb до завершения L3. В C++ итоговую доступность определяет UVTRunSession::IsReagentUnlocked.

### BFL_VT_Alchemy.PrepareMixture

`Draft: ST_VT_ExperimentDraft, Unlocked: Array<E_VT_Substance> → Validation, Mixture: ST_VT_PreparedMixture` · Pure

Проверяет выбранные вещества и формирует отдельную копию смеси для расчёта опыта.

**Вход.** `Draft` задаёт выбранные вещества и огонь. `Unlocked` содержит вещества, доступные в текущем прохождении.

**Результат.** При `Validation.bValid = true` используйте `Mixture`. Она содержит уникальные вещества в каноническом порядке, их маску, ключ состава и режим огня. При `Small` установлен `bIsProbe`.

**Отказ.** Пустой состав даёт `EmptyMixture`, закрытое вещество — `SubstanceLocked`. В обоих случаях прекратите обработку до расчёта лечения.

**Пример.** Если Sal и Orp доступны, выбор Orp, затем Sal на среднем огне даёт `[Sal, Orp]`, маску `6` и ключ `CMP_06`. У пациента и ресурсов сохраняются прежние значения.

## Связанные карточки

[[Классы/BP_VT_GameSession|BP_VT_GameSession]], [[Классы/BFL_VT_Combinatorics|BFL_VT_Combinatorics]], [[Классы/BFL_VT_Treatment|BFL_VT_Treatment]].
