---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/ui
---

# BP_VT_PlayerController

**В рабочей лавке.** В BeginPlay подключает IMC_VT_MouseKeyboard и добавляет WBP_VT_Root в окно игры. MainMenuClass передаётся в InitializeRoot. RequestNewGame запускает вступление. PlayerTick обновляет меню через RootWidget.MainMenu и блокирует камеру до завершения вступления. ResetItems вызывает возврат предметов. GetRunSession выдаёт сессию. После вступления CreateNewRun открывает первое видение. WakeUp запускает BeginReception. Когда GetEnding возвращает результат, PlayerTick блокирует управление лавкой, останавливает приём и вызывает ShowEnding один раз. До возврата в меню ввод обрабатывает TickEnding. [[Разделы/16. Рабочая сборка лавки|Рабочая сборка лавки]].

## Контракт полного демо

Принимает ввод игрока, передаёт действия сессии и обновляет сцену и интерфейс.

## Сценарий работы

При запуске контроллер получает Session, создаёт Root, подключает события и сразу читает PlayerView. Затем он принимает клики по объектам сцены и запросы экранов, проверяет доступность ввода и вызывает соответствующие методы сессии.

Нажатие огня приходит в SubmitExperiment: контроллер формирует один Request из текущей проекции. После OnStateCommitted он обновляет интерфейс, а после OnExperimentCommitted готовит окно отклика. ResetPresentation отменяет старые визуальные действия при смене прохождения.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `VTWorkshopController` → `PlayerController` |
| Ассет в проекте | `Content/VT/Framework/BP_VT_PlayerController.uasset` |
| Кто создаёт и хранит объект | Создаёт игровой фреймворк согласно настройкам GameMode и карты. |
| Жизненный цикл | BeginPlay: GI → session → bind → initial refresh. EndPlay: Unbind собственные события, Remove Widget. Tick допускается только для hover/camera, не механик. |
| Раздел | [[Разделы/09. Ввод, сцена и интерфейс\|Ввод, сцена и интерфейс]] |

Место в общей схеме: [[Разделы/01. Устройство проекта#Как связаны основные сущности|взаимодействия]], [[Разделы/01. Устройство проекта#Создание объектов и время жизни|создание и время жизни]].

[[Разделы/14. Идентификаторы и защита от повторов|Идентификаторы и защита от повторов]]: RunId, RequestId, Revision, ключи данных и порядок фиксации одного опыта.

## Собственные поля

### BP_VT_PlayerController.Session

`BP_VT_GameSession Object Reference` — Получить из GI.

### BP_VT_PlayerController.RootWidget

`WBP_VT_Root Object Reference` — Создать один раз.

### BP_VT_PlayerController.CurrentScreen

[[Справочники/Перечисления|E_VT_Screen]] — MainMenu.

### BP_VT_PlayerController.ReturnScreens

`Array<E_VT_Screen>` — Стек временных Book/Pause.

### BP_VT_PlayerController.HoveredActor

`Actor Object Reference` — Проверять Is Valid и Does Implement Interface.

### BP_VT_PlayerController.bUiBlocksWorldInput

`Boolean` — true для модальных экранов.

### BP_VT_PlayerController.bPresentationBusy

`Boolean` — Пока показывается результат; без изменения времени игры.

### BP_VT_PlayerController.InputMapping

`InputMappingContext Object Reference` — IMC_VT_MouseKeyboard.

### BP_VT_PlayerController.AthanorActor

`BP_VT_Athanor Object Reference` — Актор текущего стола.

### BP_VT_PlayerController.JarActors

`Map<E_VT_Substance,BP_VT_SubstanceJar Object Reference>` — Пять ссылок текущей сцены; пересобрать после смены карты.

## Методы и функции

[[Классы/BP_VT_PlayerController#BP_VT_PlayerController.InitializeUI|InitializeUI]] · [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.RefreshUI|RefreshUI]] · [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.OpenScreen|OpenScreen]] · [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.CloseOverlay|CloseOverlay]] · [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.UpdateHover|UpdateHover]] · [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.HandlePrimaryClick|HandlePrimaryClick]] · [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.SubmitExperiment|SubmitExperiment]] · [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.HandleStateCommitted|HandleStateCommitted]] · [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.FinishFeedback|FinishFeedback]] · [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.ReturnToMainMenu|ReturnToMainMenu]] · [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.ResetPresentation|ResetPresentation]] · [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.SelectSubstance|SelectSubstance]] · [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.RemoveSubstance|RemoveSubstance]] · [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.RefreshAlchemyWorld|RefreshAlchemyWorld]] · [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.InitializeAlchemyActors|InitializeAlchemyActors]] · [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.HandleExperimentCommitted|HandleExperimentCommitted]]

### BP_VT_PlayerController.InitializeUI

`() → void`

Создать Root, привязать события, сразу RefreshUI.

**Вызов.** Инициализация контроллера после готовности сервисов; один раз.

### BP_VT_PlayerController.RefreshUI

`() → void`

Session.GetPlayerView → Root.Render.

**Вызов.** Обработчики состояния и начальная настройка контроллера.

### BP_VT_PlayerController.OpenScreen

`Screen: E_VT_Screen → void`

Сверить экран с Phase; Book/Pause сохраняют возврат.

### BP_VT_PlayerController.CloseOverlay

`() → void`

Вернуть предыдущий допустимый экран.

### BP_VT_PlayerController.UpdateHover

`() → void`

Трассировка курсора, интерфейс, подсветка.

**Вызов.** Обработка наведения в контроллере.

### BP_VT_PlayerController.HandlePrimaryClick

`() → void`

Один вызов Interact при доступности.

**Вызов.** Обработчик основного действия мыши в контроллере.

### BP_VT_PlayerController.SubmitExperiment

`Fire: E_VT_FireLevel → Validation`

Обработчик кнопки огня: копировать Draft, присвоить Fire, RunId/RequestId/ExpectedRevision и сразу вызвать TryExecuteExperiment.

**Вход.** `Fire` берётся с нажатой кнопки. Контроллер копирует подготовку, RunId и ревизию из одного снимка, записывает Fire в копию и создаёт RequestId один раз.

**Результат.** По `Validation` интерфейс различает отказ и принятый запрос. После принятия показ отклика начинается по событию сессии.

**Вызов.** [[Классы/WBP_VT_Root|WBP_VT_Root]]: обработчик OnExperimentRequested.

### BP_VT_PlayerController.HandleStateCommitted

`Revision: Integer → void`

RefreshUI; выбрать финал при Ending.

**Вызов.** Session.OnStateCommitted.

### BP_VT_PlayerController.FinishFeedback

`() → void` · Custom Event

Custom Event от Root/анимации; снять bPresentationBusy.

**Вызов.** [[Классы/WBP_VT_Root#WBP_VT_Root.CompleteFeedback|WBP_VT_Root.CompleteFeedback]].

### BP_VT_PlayerController.ReturnToMainMenu

`() → void`

После подтверждения выхода вызвать GI.EndRun; очистить оверлеи и открыть MainMenu без сохранения.

### BP_VT_PlayerController.ResetPresentation

`() → void`

Отменить таймеры уведомлений и старый отклик; очистить стек экранов и hover при новом RunId/выходе.

**Вызов.** Контроллер перед новым запуском или при выходе.

### BP_VT_PlayerController.SelectSubstance

`Substance: E_VT_Substance → Validation`

Добавить один доступный компонент через TrySetDraft; повторный клик по выбранному сосуду — NoChange без новой ревизии.

**Вызов.** [[Классы/BP_VT_SubstanceJar#BP_VT_SubstanceJar.Interact|BP_VT_SubstanceJar.Interact]].

### BP_VT_PlayerController.RemoveSubstance

`Substance: E_VT_Substance → Validation`

Клик по занятому слоту: удалить компонент из Draft; отсутствие — NoChange. При удалении Hg очистить направление.

**Вызов.** Обработка клика по занятому слоту.

### BP_VT_PlayerController.RefreshAlchemyWorld

`View: ST_VT_PlayerView → void`

SetAvailability на сосудах и SyncSlots на атаноре после Commit; начальный показ без полёта всех сосудов.

**Вызов.** Контроллер при обновлении PlayerView.

### BP_VT_PlayerController.InitializeAlchemyActors

`() → void`

При загрузке карты один раз собрать AthanorActor и JarActors по TargetId; проверить дубли и отсутствующие ссылки.

**Вызов.** Контроллер при настройке текущей карты.

### BP_VT_PlayerController.HandleExperimentCommitted

`Record: ST_VT_ExperimentRecord → void`

GetPlayerView → BuildExperimentFeedback → Root.ShowFeedback; при Ending не открывать окно поверх финала.

**Вызов.** Session.OnExperimentCommitted.

## Связанные карточки

[[Классы/BP_VT_GameSession|BP_VT_GameSession]], [[Классы/WBP_VT_Root|WBP_VT_Root]], [[Классы/BPI_VT_Interactable|BPI_VT_Interactable]], [[Классы/BP_VT_CameraPawn|BP_VT_CameraPawn]], [[Классы/BFL_VT_Presentation|BFL_VT_Presentation]].
