---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/patients
  - system/ui
---

# WBP_VT_Visit

**В рабочей лавке.** Диалог рисует UVTWorkshopRoot. FVTDialogueLayout задаёт четыре ответа и кнопку «Назад». Диалог, ожидание у прилавка, Атанор и осмотр относятся к одному визиту. В режиме Treatment выбор ведёт `FVTInspectionSelection`, запрос проверяет `UVTRunSession::TryInspect`. Карточка и лист осмотра получают открытые сведения из `FVTInspectionView`.

Показывает диалог и осмотр пациента и позволяет закончить визит.

## Сценарий работы

[[03 Игровые системы#Core — исследование и лечение пациента|Core]] и [[03 Игровые системы#Meta — развитие прохождения|Meta]] · Просьба и осмотр определяют цель текущего лечения. Сюжетные разговоры и исход визита связывают встречи.

Во время визита экран показывает диалог и доступные области осмотра. Реально показанная реплика вызывает OnDialogueRead, выбранный ответ — OnDialogueOptionChosen, выбранный симптом — OnInspectRequested.

Root и контроллер передают эти действия сессии. OnEndVisitRequested просит завершить визит, после чего сессия проверяет результат и меняет состояние. Render обновляет отображение и сам не отправляет игровые Command.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `UserWidget` |
| План размещения ассета | `Content/VT/UI/Widgets/WBP_VT_Visit.uasset` |
| Кто создаёт и хранит объект | Создаёт и удерживает [[Классы/WBP_VT_Root\|WBP_VT_Root]] в ScreenWidgets; родитель по наследованию UserWidget. |
| Жизненный цикл | Создаёт WBP_VT_Root. Делегаты команд связывает PC/Root один раз; при удалении отвязать. Наследование от UserWidget, не от Root. |
| Раздел | [[Разделы/09. Ввод, сцена и интерфейс\|Ввод, сцена и интерфейс]] |

## Собственные поля

### WBP_VT_Visit.View

[[Справочники/Структуры данных#ST_VT_PlayerView|ST_VT_PlayerView]] — Проекция для отображения.

## Методы и функции

### WBP_VT_Visit.Render

`NewView: ST_VT_PlayerView → void` · Public по проекту

Заполнить текст/состояние кнопок; не вызывать игровые команды.

**Вызов.** WBP_VT_Root / PlayerController.

## Делегаты и подписчики

### WBP_VT_Visit.OnDialogueRead

`OnDialogueRead(NodeId: Name)` · Event Dispatcher

**Условие отправки.** Одна отображённая реплика.

**Получатель.** WBP_VT_Root → контроллер → Session. TryReadDialogueNode после фактического показа, не из Render.

### WBP_VT_Visit.OnDialogueOptionChosen

`OnDialogueOptionChosen(OptionId: Name)` · Event Dispatcher

**Условие отправки.** Вариант ответа.

**Получатель.** WBP_VT_Root → контроллер → Session. TryChooseDialogueOption с актуальной Revision.

### WBP_VT_Visit.OnInspectRequested

`OnInspectRequested(Request: FVTInspectionRequest)` · Event Dispatcher

**Условие отправки.** Доступная область осмотра.

**Получатель.** WBP_VT_Root → контроллер → Session. TryInspect; подготовку не очищать.

### WBP_VT_Visit.OnEndVisitRequested

`OnEndVisitRequested()` · Event Dispatcher

**Условие отправки.** Завершить визит.

**Получатель.** WBP_VT_Root → контроллер → Session. TryEndVisit; затем приёмная.

## Связанные карточки

[[Классы/WBP_VT_Root|WBP_VT_Root]], [[Классы/BP_VT_GameSession|BP_VT_GameSession]], [[Классы/BP_VT_Visitor|BP_VT_Visitor]], [[Классы/WBP_VT_Athanor|WBP_VT_Athanor]].
