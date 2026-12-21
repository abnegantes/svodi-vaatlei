---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/ui
---

# WBP_VT_Root

**В рабочей лавке.** Создаётся один раз контроллером. InitializeRoot помещает WBP_VT_MainMenu в Overlay. HandleNewGameRequested передаёт запрос контроллеру. CloseOpening снимает подписку и освобождает меню. NativePaint рисует подсказки, осмотр, диалог и Око. Вечерний экран реализован методами `ShowOfferings`, `UpdateOfferings` и `PaintOfferings` в `VTOfferings.cpp`. После завершения обмена экран занимает `PaintVision`. ShowVision и CloseVision управляют карточкой и видеоплеером. ShowEnding, PaintEnding и CloseEnding обслуживают итоговый экран. Области нажатий определяют FVTDialogueLayout и FInspectLayout. OnGraceChanged вызывает RefreshGrace. [[Разделы/16. Рабочая сборка лавки|Рабочая сборка лавки]].

## Контракт полного демо

Размещает экраны, уведомления и окно отклика, связывая их с контроллером.

## Сценарий работы

Контроллер создаёт Root и передаёт себя в InitializeRoot. Root создаёт дочерние экраны, подключает их запросы к OwnerController и отдельно держит уведомления и окно результата.

Render получает разрешённую проекцию и показывает нужный экран. ShowFeedback открывает результат одного опыта; CompleteFeedback проверяет RequestId и RunId перед снятием блокировки через контроллер. Старый отклик не должен завершать показ нового опыта.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `VTWorkshopRoot` → `UserWidget` |
| Ассет в проекте | `Content/VT/UI/Widgets/WBP_VT_Root.uasset` |
| Кто создаёт и хранит объект | Создаёт и удерживает PlayerController через RootWidget. |
| Жизненный цикл | Create Widget в PC. Refresh по событиям, без Bind-функций, вычисляющих механику каждый кадр. |
| Раздел | [[Разделы/09. Ввод, сцена и интерфейс\|Ввод, сцена и интерфейс]] |

Место в общей схеме: [[Разделы/01. Устройство проекта#Как связаны основные сущности|взаимодействия]], [[Разделы/01. Устройство проекта#Создание объектов и время жизни|создание и время жизни]].

## Собственные поля

### WBP_VT_Root.OwnerController

`BP_VT_PlayerController Object Reference` — Передать при Initialize.

### WBP_VT_Root.LastView

[[Справочники/Структуры данных#ST_VT_PlayerView|ST_VT_PlayerView]] — Последняя проекция; не источник истины.

### WBP_VT_Root.ScreenWidgets

`Map<E_VT_Screen,UserWidget Object Reference>` — Созданные дочерние экраны.

### WBP_VT_Root.NotificationWidget

`WBP_VT_Notification Object Reference` — Отдельный слой уведомлений; не элемент ScreenWidgets и не [[Справочники/Перечисления|E_VT_Screen]].

### WBP_VT_Root.FeedbackWidget

`WBP_VT_ExperimentFeedback Object Reference` — Отдельное окно результата, не запись книги.

### WBP_VT_Root.LastFeedbackRequestId

`Guid` — Защита повторного показа одного результата.

## Методы и функции

### WBP_VT_Root.InitializeRoot

`Controller: BP_VT_PlayerController → void`

Создать экранные виджеты и отдельный NotificationWidget; один раз подключить их команды к OwnerController.

**Вызов.** [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.InitializeUI|BP_VT_PlayerController.InitializeUI]].

### WBP_VT_Root.Render

`View: ST_VT_PlayerView, Screen: E_VT_Screen → void` · Public по проекту

Перерисовать без мутации сессии.

**Вызов.** [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.RefreshUI|BP_VT_PlayerController.RefreshUI]].

### WBP_VT_Root.ShowFeedback

`Feedback: ST_VT_ExperimentFeedbackView → void` · Custom Event

Показать результат один раз для данного RunId/RequestId; при Отрешении приоритет у финального экрана.

**Вызов.** [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.HandleExperimentCommitted|BP_VT_PlayerController.HandleExperimentCommitted]].

### WBP_VT_Root.CompleteFeedback

`RequestId: Guid, RunId: Guid → void`

Проверить текущий показанный опыт и запуск, затем Controller.FinishFeedback; старые события игнорировать.

**Условия.** Сверьте оба идентификатора с текущим окном. Завершение анимации прошлого опыта или прошлого запуска оставляет текущую блокировку активной.

**Вызов.** окончание показа отклика.

## Связанные карточки

[[Классы/BP_VT_PlayerController|BP_VT_PlayerController]], [[Классы/WBP_VT_Athanor|WBP_VT_Athanor]], [[Классы/WBP_VT_Notification|WBP_VT_Notification]], [[Классы/WBP_VT_ExperimentFeedback|WBP_VT_ExperimentFeedback]].
