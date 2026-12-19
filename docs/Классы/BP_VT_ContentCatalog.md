---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/content
---

# BP_VT_ContentCatalog

Находит определения игрового контента в авторских таблицах и проверяет связи между записями.

## Сценарий работы

Перед началом игры ValidateCatalog проверяет данные и связи между ними. Во время лечения комбинаторная система передаёт ConditionId в GetCondition и получает строку правил из ConditionsTable.

Каталог возвращает признак наличия записи вместе с данными. Отсутствующую строку нельзя считать успешным чтением пустого правила. GetCombinationCase предназначен для тестовой карты; готовые ответы проверочного снимка не заменяют рабочий расчёт.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `Object` |
| План размещения ассета | `Content/VT/Data/Catalog/BP_VT_ContentCatalog.uasset` |
| Кто создаёт и хранит объект | Создаёт и удерживает GameInstance; Construct Object, Outer = GameInstance. |
| Жизненный цикл | Создаётся GI один раз; ссылки таблиц назначаются в Class Defaults. |
| Раздел | [[Разделы/02. Контент, структуры и идентификаторы\|Контент, структуры и идентификаторы]] |

Место в общей схеме: [[Разделы/01. Устройство проекта#Как связаны основные сущности|взаимодействия]], [[Разделы/01. Устройство проекта#Создание объектов и время жизни|создание и время жизни]].

**Схема таблиц предварительная; согласование с преподавателем ожидается.** Поля и методы ниже описывают текущий вариант доступа к данным. После согласования разбиения и типов строк обновить связанные поля, методы чтения и ValidateCatalog. [[Разделы/02. Контент, структуры и идентификаторы#Статус схемы данных|Назначение таблиц и статус схемы]].

## Собственные поля

### BP_VT_ContentCatalog.CharactersTable

`DataTable Object Reference` — DT_VT_Characters / [[Справочники/Структуры данных#ST_VT_CharacterRow|ST_VT_CharacterRow]].

### BP_VT_ContentCatalog.VisitsTable

`DataTable Object Reference` — DT_VT_Visits / [[Справочники/Структуры данных#ST_VT_VisitRow|ST_VT_VisitRow]].

### BP_VT_ContentCatalog.ConditionsTable

`DataTable Object Reference` — DT_VT_Conditions / [[Справочники/Структуры данных#ST_VT_ConditionRow|ST_VT_ConditionRow]].

### BP_VT_ContentCatalog.ParametersTable

`DataTable Object Reference` — DT_VT_Parameters / [[Справочники/Структуры данных#ST_VT_ParameterRow|ST_VT_ParameterRow]].

### BP_VT_ContentCatalog.SubstancesTable

`DataTable Object Reference` — DT_VT_Substances / [[Справочники/Структуры данных#ST_VT_SubstanceRow|ST_VT_SubstanceRow]].

### BP_VT_ContentCatalog.DialogueTable

`DataTable Object Reference` — DT_VT_Dialogue / [[Справочники/Структуры данных#ST_VT_DialogueRow|ST_VT_DialogueRow]].

### BP_VT_ContentCatalog.SymptomsTable

`DataTable Object Reference` — DT_VT_Symptoms / [[Справочники/Структуры данных#ST_VT_SymptomRow|ST_VT_SymptomRow]].

### BP_VT_ContentCatalog.BookTable

`DataTable Object Reference` — DT_VT_BookEntries / [[Справочники/Структуры данных#ST_VT_BookEntryRow|ST_VT_BookEntryRow]].

### BP_VT_ContentCatalog.ReactionsTable

`DataTable Object Reference` — DT_VT_Reactions / [[Справочники/Структуры данных#ST_VT_ReactionRow|ST_VT_ReactionRow]].

### BP_VT_ContentCatalog.OffersTable

`DataTable Object Reference` — DT_VT_Offers / [[Справочники/Структуры данных#ST_VT_OfferRow|ST_VT_OfferRow]].

### BP_VT_ContentCatalog.ContentVersion

`Integer` — 1.

### BP_VT_ContentCatalog.NightmaresTable

`DataTable Object Reference` — DT_VT_Nightmares / [[Справочники/Структуры данных#ST_VT_NightmareRow|ST_VT_NightmareRow]]: ночь 1/2 и тип; вступление отдельной строкой.

### BP_VT_ContentCatalog.CompoundPropertiesTable

`DataTable Object Reference` — DT_VT_CompoundProperties / [[Справочники/Структуры данных#ST_VT_CompoundPropertyRow|ST_VT_CompoundPropertyRow]]; открывать только наблюдавшееся свойство.

### BP_VT_ContentCatalog.CombinationCasesTable

`DataTable Object Reference` — DT_VT_CombinationCases / [[Справочники/Структуры данных#ST_VT_CombinationCaseRow|ST_VT_CombinationCaseRow]]; необязательно для обычной игры, обязательно для проверки полного снимка.

## Методы и функции

[[Классы/BP_VT_ContentCatalog#BP_VT_ContentCatalog.ValidateCatalog|ValidateCatalog]] · [[Классы/BP_VT_ContentCatalog#BP_VT_ContentCatalog.GetCharacter|GetCharacter]] · [[Классы/BP_VT_ContentCatalog#BP_VT_ContentCatalog.GetVisit|GetVisit]] · [[Классы/BP_VT_ContentCatalog#BP_VT_ContentCatalog.GetCondition|GetCondition]] · [[Классы/BP_VT_ContentCatalog#BP_VT_ContentCatalog.GetParameter|GetParameter]] · [[Классы/BP_VT_ContentCatalog#BP_VT_ContentCatalog.GetSubstance|GetSubstance]] · [[Классы/BP_VT_ContentCatalog#BP_VT_ContentCatalog.GetDialogueNode|GetDialogueNode]] · [[Классы/BP_VT_ContentCatalog#BP_VT_ContentCatalog.GetSymptom|GetSymptom]] · [[Классы/BP_VT_ContentCatalog#BP_VT_ContentCatalog.GetBookEntry|GetBookEntry]] · [[Классы/BP_VT_ContentCatalog#BP_VT_ContentCatalog.GetReaction|GetReaction]] · [[Классы/BP_VT_ContentCatalog#BP_VT_ContentCatalog.GetOffer|GetOffer]] · [[Классы/BP_VT_ContentCatalog#BP_VT_ContentCatalog.GetNightmare|GetNightmare]] · [[Классы/BP_VT_ContentCatalog#BP_VT_ContentCatalog.GetCompoundGrants|GetCompoundGrants]] · [[Классы/BP_VT_ContentCatalog#BP_VT_ContentCatalog.GetCombinationCase|GetCombinationCase]]

### BP_VT_ContentCatalog.ValidateCatalog

`Rules: BP_VT_RulesProfile → Validation, Errors: Array<Text>`

Все ID, диапазоны, группы, ссылки и тексты.

### BP_VT_ContentCatalog.GetCharacter

`Id: Name → bFound: Boolean, Row: ST_VT_CharacterRow` · Pure

Нет строки — bFound=false, не пустой успешный результат.

### BP_VT_ContentCatalog.GetVisit

`Id: Name → bFound: Boolean, Row: ST_VT_VisitRow` · Pure

Нет строки — bFound=false, не пустой успешный результат.

### BP_VT_ContentCatalog.GetCondition

`Id: Name → bFound: Boolean, Row: ST_VT_ConditionRow` · Pure

Нет строки — bFound=false, не пустой успешный результат.

### BP_VT_ContentCatalog.GetParameter

`Id: Name → bFound: Boolean, Row: ST_VT_ParameterRow` · Pure

Нет строки — bFound=false, не пустой успешный результат.

### BP_VT_ContentCatalog.GetSubstance

`Id: Name → bFound: Boolean, Row: ST_VT_SubstanceRow` · Pure

Нет строки — bFound=false, не пустой успешный результат.

### BP_VT_ContentCatalog.GetDialogueNode

`Id: Name → bFound: Boolean, Row: ST_VT_DialogueRow` · Pure

Нет строки — bFound=false, не пустой успешный результат.

### BP_VT_ContentCatalog.GetSymptom

`Id: Name → bFound: Boolean, Row: ST_VT_SymptomRow` · Pure

Нет строки — bFound=false, не пустой успешный результат.

### BP_VT_ContentCatalog.GetBookEntry

`Id: Name → bFound: Boolean, Row: ST_VT_BookEntryRow` · Pure

Нет строки — bFound=false, не пустой успешный результат.

### BP_VT_ContentCatalog.GetReaction

`Id: Name → bFound: Boolean, Row: ST_VT_ReactionRow` · Pure

Нет строки — bFound=false, не пустой успешный результат.

### BP_VT_ContentCatalog.GetOffer

`Id: Name → bFound: Boolean, Row: ST_VT_OfferRow` · Pure

Нет строки — bFound=false, не пустой успешный результат.

### BP_VT_ContentCatalog.GetNightmare

`NightIndex: Integer, Tier: E_VT_NightmareTier → bFound: Boolean, Row: ST_VT_NightmareRow`

Точная запись для пары ночь/тип; без общей очереди случайных Кошмаров.

### BP_VT_ContentCatalog.GetCompoundGrants

`Substances: Array<E_VT_Substance>, ReactionIds: Array<Name> → Grants: Array<ST_VT_BookGrant>, PropertyIds: Array<Name>`

Соответствие нормализованного состава и фактически обнаруженного действия; только при улучшении.

### BP_VT_ContentCatalog.GetCombinationCase

`Id: Name → bFound: Boolean, Row: ST_VT_CombinationCaseRow`

Только для карты проверки: Get Data Table Row по точному RowName; тестовый снимок не заменяет runtime-расчёт.

## Связанные карточки

[[Классы/BP_VT_GameInstance|BP_VT_GameInstance]], [[Классы/BFL_VT_Combinatorics|BFL_VT_Combinatorics]], [[Классы/BFL_VT_Presentation|BFL_VT_Presentation]], [[Классы/BP_VT_ArchitectureTest|BP_VT_ArchitectureTest]].
