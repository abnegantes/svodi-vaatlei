---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/ui
---

# BFL_VT_Presentation

Готовит для экранов сведения, доступные игроку на текущем этапе.

## Сценарий работы

После изменения состояния контроллеру нужны сведения для экрана. Через GetPlayerView вызывается BuildPlayerView, которая превращает внутренний State в разрешённую игроку проекцию.

Для уже принятого опыта BuildExperimentFeedback собирает видимые изменения и реакции из Record. BuildBookView включает только открытые разделы книги. Эти функции не должны раскрывать скрытые глубины, рецепты и будущий исход до опыта.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `BlueprintFunctionLibrary` |
| План размещения ассета | `Content/VT/Gameplay/Functions/BFL_VT_Presentation.uasset` |
| Кто создаёт и хранит объект | Экземпляр не создаётся; библиотеку вызывает Session или тестовый Actor. |
| Жизненный цикл | Экземпляра нет; функции вызываются по мере необходимости. |
| Раздел | [[Разделы/09. Ввод, сцена и интерфейс\|Ввод, сцена и интерфейс]] |

## Методы и функции

[[Классы/BFL_VT_Presentation#BFL_VT_Presentation.BuildPlayerView|BuildPlayerView]] · [[Классы/BFL_VT_Presentation#BFL_VT_Presentation.BuildCostView|BuildCostView]] · [[Классы/BFL_VT_Presentation#BFL_VT_Presentation.BuildBookView|BuildBookView]] · [[Классы/BFL_VT_Presentation#BFL_VT_Presentation.BuildReactionLines|BuildReactionLines]] · [[Классы/BFL_VT_Presentation#BFL_VT_Presentation.BuildExperimentFeedback|BuildExperimentFeedback]]

### BFL_VT_Presentation.BuildPlayerView

`State: ST_VT_RunState, Catalog: BP_VT_ContentCatalog, Rules: BP_VT_RulesProfile → View: ST_VT_PlayerView` · Pure

Не отдавать рецепты, глубины и будущий прогноз.

### BFL_VT_Presentation.BuildCostView

`State: ST_VT_RunState, Fire: E_VT_FireLevel, Rules: BP_VT_RulesProfile → Cost: ST_VT_CostView` · Pure

UI показывает цены нагрева 1/2/3 и возврат 1 за полный успех Medium/Strong. Купон обнуляет только Small. Результат применения заранее скрыт.

### BFL_VT_Presentation.BuildBookView

`Entries: Array<ST_VT_BookEntryState>, Catalog: BP_VT_ContentCatalog → Views: Array<ST_VT_BookEntryView>` · Pure

Включать лишь RevealedSectionIds.

### BFL_VT_Presentation.BuildReactionLines

`Record: ST_VT_ExperimentRecord, Catalog: BP_VT_ContentCatalog → Lines: Array<Text>` · Pure

Получить ReactionIds, Format Text с контекстом места и Мизвы; не показывать скрытые глубины.

### BFL_VT_Presentation.BuildExperimentFeedback

`Record: ST_VT_ExperimentRecord, View: ST_VT_PlayerView, Catalog: BP_VT_ContentCatalog → Feedback: ST_VT_ExperimentFeedbackView` · Pure

Из уже зафиксированного события; для Small только прогноз и известные затраты. Скрытые глубины/рецепты не попадают в View.

## Связанные карточки

[[Классы/BP_VT_GameSession|BP_VT_GameSession]], [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]], [[Классы/BP_VT_ContentCatalog|BP_VT_ContentCatalog]], [[Классы/WBP_VT_ExperimentFeedback|WBP_VT_ExperimentFeedback]].
