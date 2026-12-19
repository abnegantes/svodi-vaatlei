---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/combinatorics
---

# BFL_VT_Combinatorics

Собирает лечебный запрос и возвращает результат расчёта для выбранной цели.

## Сценарий работы

[[03 Игровые системы#Core — исследование и лечение пациента|Core]] · Расчёт реакции на конкретное сочетание цели, веществ и огня.

Сессия передаёт текущее состояние, Request и подготовленную смесь в BuildTreatmentQuery. Получившийся Query содержит данные выбранной цели, а MakeQueryKey создаёт строку для сопоставления расчётных входов.

ResolveQuery читает правило болезни через Catalog.GetCondition либо выбирает прямое воздействие на Мизву, затем обращается к лечебной библиотеке. Response возвращается сессии; QueryKey не заменяет RequestId и не фиксирует результат в прохождении.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `BlueprintFunctionLibrary` |
| План размещения ассета | `Content/VT/Gameplay/Functions/BFL_VT_Combinatorics.uasset` |
| Кто создаёт и хранит объект | Экземпляр не создаётся; библиотеку вызывает Session или тестовый Actor. |
| Жизненный цикл | Чистые функции; экземпляры и изменяемое состояние отсутствуют. |
| Раздел | [[Разделы/07. Комбинаторная таблица —  данные, запросы и ответ в Unreal Engine\|Комбинаторная таблица: данные, запросы и ответ в Unreal Engine]] |

[[Разделы/14. Идентификаторы и защита от повторов|Идентификаторы и защита от повторов]]: RunId, RequestId, Revision, ключи данных и порядок фиксации одного опыта.

## Методы и функции

### BFL_VT_Combinatorics.BuildTreatmentQuery

`State: ST_VT_RunState, Request: ST_VT_ExperimentRequest, Mixture: ST_VT_PreparedMixture, ContentVersion: Integer → Query: ST_VT_TreatmentQuery` · Pure

После общей валидации; скопировать только активную цель, прогресс, место и Мизву.

### BFL_VT_Combinatorics.MakeQueryKey

`Query: ST_VT_TreatmentQuery → Key: String` · Pure

Канонический ключ всех расчётных входов; полезен для тестов, не заменяет RequestId защиты повторной команды.

**Сравнение.** Одинаковые нормализованные входы дают одинаковый ключ. Изменение прогресса пациента может изменить ключ даже при прежнем составе. Для проверки повторного нажатия сессия использует `RequestId`.

### BFL_VT_Combinatorics.ResolveQuery

`Query: ST_VT_TreatmentQuery, Catalog: BP_VT_ContentCatalog, Rules: BP_VT_RulesProfile → Response: ST_VT_TreatmentResponse` · Pure

Для Condition получить строку и вызвать [[Классы/BFL_VT_Treatment|BFL_VT_Treatment]]; для Mizva вызвать прямой расчёт. Отсутствие строки — InvalidContent, не NoEffect.

**Вход.** `Query` описывает цель и состояние до опыта. `Catalog` предоставляет правило по `ConditionId`, а `Rules` — параметры активного профиля.

**Результат.** Для цели Condition рассчитывается реакция болезни. Для Mizva рассчитывается воздействие на Мизву. Сессия использует успешный `Response` для определения цены и фиксации.

**Отказ.** Если обязательная строка отсутствует, вернуть `InvalidContent`. Игровой исход `NoEffect` означает допустимый расчёт. [[Разделы/07. Комбинаторная таблица —  данные, запросы и ответ в Unreal Engine|Запрос и ответ]].

## Связанные карточки

[[Классы/BP_VT_GameSession|BP_VT_GameSession]], [[Классы/BP_VT_ContentCatalog|BP_VT_ContentCatalog]], [[Классы/BFL_VT_Alchemy|BFL_VT_Alchemy]], [[Классы/BFL_VT_Treatment|BFL_VT_Treatment]].
