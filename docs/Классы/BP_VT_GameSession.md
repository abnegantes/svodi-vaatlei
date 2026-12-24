---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/session
  - system/patients
  - system/alchemy
  - system/treatment
  - system/book
---

# BP_VT_GameSession

**В рабочей лавке.** Часть контракта реализует UVTRunSession при GameInstance. В ней хранятся FVTVisitQueue, Благодать, дневной запас вьюнка, FVTAthanorState и FVTBookState. TryApplyCompound записывает результат в историю визита. BookExperiment учитывает полезные ингредиенты, MarkBookRead фиксирует прочтение статей. `UVTRunSession::TryIgnite(Heat, Coupon)` проверяет режим Атанора, рецепт, свободное место и выбранный купон. Без купона огни I, II и III дают соответственно 1, 2 и 3 Благодати. Только платный огонь I добавляет один Остаток. Бесплатная малая проба создаёт колбу и расходует один действующий купон без прироста Благодати и Остатков. Чаша читает `UVTRunSession::GetResidue()`. Око использует общий с лавкой обработчик `RefreshGrace` и медную дымку при росте Благодати. Нагрев сам по себе не открывает лечение. Кнопка «К лечению» открывает осмотр активного пациента. `FVTFlaskInput` хранит состояние переноса и подтверждения. `TryMoveCompound` проверяет идентификатор исходной колбы и свободное место на стойке. `TryDiscardCompound` сверяет идентификатор перед удалением. Готовые составы в центре Атанора и на трёх местах левой стойки сохраняются до применения, подтверждённого удаления или новой игры. Прощание, смена пациента и отдых сохраняют колбы, их рецепты и Остатки. Выход в лавку сохраняет также содержимое пяти чаш. При прощании чаши освобождаются. Новая игра очищает весь стол и обнуляет Остатки. CreateNewRun начинает прохождение. `TryRest` открывает фазу `Offerings` в первые два вечера и сразу выбирает финал в третий. Сессия хранит купоны `FVTProbeCoupon`, открытые индексы `UnlockedWords` и журнал принятых запросов `AcceptedOffers`. Баланс хранится только в `FVTAthanorState::Residue`. `BeginOfferingExit` блокирует обмен на время угасания алтаря. TryFinishOfferings фиксирует видение до сна. TryCompleteIntro открывает первый день без списания. TryCompleteNightmare переводит на следующий день, восстанавливает запас касаний и один раз снимает 4 Благодати. GetCuredPatients возвращает число зачтённых лечебных визитов. TryEndVisit фиксирует успех один раз по VisitId, когда устранены все нарушения и Мизва равна 3 или 4. За выбор финала отвечает VTResolveEnding. Текущий визит доступен через CurrentTreatment(), история визита — через TreatmentFor(VisitId). OpenTreatment() и CloseTreatment() меняют режим, сохраняя тот же объект визита. Полный контракт лечения описан ниже.

**Границы прохождения.** `TryEndVisit()` освобождает чаши и снимает привязку к визиту. `CreateNewRun()` сбрасывает очередь, стол, ресурсы, финал и счётчик вылеченных. Первый день начинается с одного касания вьюнка.

Хранит состояние прохождения и фиксирует действия игрока после проверки.

## Сценарий работы

[[03 Игровые системы#Core — исследование и лечение пациента|Core]] и [[03 Игровые системы#Meta — развитие прохождения|Meta]] · Опыт меняет текущего пациента. Его цена и открытия учитываются в общем состоянии прохождения.

После нажатия «Применить» контроллер передаёт Request с ID колбы в TryExecuteExperiment. Сессия проверяет актуальность запроса, поручает библиотекам подготовить смесь и рассчитать результат, затем собирает Candidate — предполагаемое новое состояние.

CommitState принимает согласованное изменение целиком. Сессия уведомляет подписчиков о новом состоянии и выполненном опыте; контроллер читает GetPlayerView и обновляет экран. Ошибочный запрос не должен повторно списывать ресурсы или менять пациента.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `Object` |
| План размещения ассета | `Content/VT/Gameplay/Session/BP_VT_GameSession.uasset` |
| Кто создаёт и хранит объект | Создаёт и удерживает GameInstance; Construct Object, Outer = GameInstance. |
| Жизненный цикл | Construct Object from Class в GI, Outer = GI; сильная ссылка Session обязательна. Все команды синхронны, без Delay/Timeline/Async. |
| Раздел | [[Разделы/03. Прохождение, дни и ресурсы\|Прохождение, дни и ресурсы]] |

Место в общей схеме: [[Разделы/01. Устройство проекта#Как связаны основные сущности|взаимодействия]], [[Разделы/01. Устройство проекта#Создание объектов и время жизни|создание и время жизни]].

[[Разделы/14. Идентификаторы и защита от повторов|Идентификаторы и защита от повторов]]: RunId, RequestId, Revision, ключи данных и порядок фиксации одного опыта.

## Собственные поля

### BP_VT_GameSession.State

[[Справочники/Структуры данных#ST_VT_RunState|ST_VT_RunState]] — Private; запись только через методы сессии.

### BP_VT_GameSession.Catalog

`BP_VT_ContentCatalog Object Reference` — Private; передать в Initialize.

### BP_VT_GameSession.Rules

`BP_VT_RulesProfile Object Reference` — Private; неизменный профиль.

### BP_VT_GameSession.bIsCommitting

`Boolean` — Защита повторного входа; не сохраняется.

### BP_VT_GameSession.ProcessedRequestIds

`Set<Guid>` — Только текущий запуск: защита повторного опыта; очищается при новой игре.

## Методы и функции

[[Классы/BP_VT_GameSession#BP_VT_GameSession.Initialize|Initialize]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.CreateNewRun|CreateNewRun]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.GetSnapshot|GetSnapshot]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.GetPlayerView|GetPlayerView]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.InitializeDay|InitializeDay]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.TryCompleteIntro|TryCompleteIntro]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.TryInviteVisitor|TryInviteVisitor]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.TryReadDialogueNode|TryReadDialogueNode]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.TryChooseDialogueOption|TryChooseDialogueOption]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.TryInspect|TryInspect]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.TrySetDraft|TrySetDraft]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.TryGround|TryGround]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.TryEndVisit|TryEndVisit]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.TryBeginDayEnd|TryBeginDayEnd]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.TrySkipRemainingVisits|TrySkipRemainingVisits]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.TryBuyOffering|TryBuyOffering]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.TryFinishOfferings|TryFinishOfferings]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.TryCompleteNightmare|TryCompleteNightmare]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.TryMarkBookRead|TryMarkBookRead]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.TryAcknowledgeNotification|TryAcknowledgeNotification]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.GrantBookSections|GrantBookSections]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.CommitState|CommitState]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.GrantExperimentKnowledge|GrantExperimentKnowledge]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.ResetRun|ResetRun]] · [[Классы/BP_VT_GameSession#BP_VT_GameSession.TryExecuteExperiment|TryExecuteExperiment]]

### BP_VT_GameSession.Initialize

`InCatalog: BP_VT_ContentCatalog, InRules: BP_VT_RulesProfile → Validation`

Явная инициализация Construct Object; у Object нет BeginPlay.

**Вызов.** [[Классы/BP_VT_GameInstance#BP_VT_GameInstance.InitializeServices|BP_VT_GameInstance.InitializeServices]] после Construct Object.

### BP_VT_GameSession.CreateNewRun

`() → Validation`

Собрать Intro, день 1; выдачи через InitializeDay.

**Вызов.** [[Классы/BP_VT_GameInstance#BP_VT_GameInstance.StartNewGame|BP_VT_GameInstance.StartNewGame]].

### BP_VT_GameSession.GetSnapshot

`() → Snapshot: ST_VT_RunState` · Pure

Копия для расчёта и проверок, не сохранение на диск и не данные для WBP.

**Вызов.** Расчёт и проверочный Actor; не пользовательские виджеты.

### BP_VT_GameSession.GetPlayerView

`() → View: ST_VT_PlayerView` · Pure

Через [[Классы/BFL_VT_Presentation|BFL_VT_Presentation]].

**Вызов.** [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]] при обновлении интерфейса.

### BP_VT_GameSession.InitializeDay

`Candidate: ST_VT_RunState, DayIndex: Integer → Updated: ST_VT_RunState, Validation` · Private

Изменяет только переданную копию, сам не вызывает CommitState.

### BP_VT_GameSession.TryCompleteIntro

`ExpectedRevision: Integer → Validation`

Intro → Reception; не выдавать день повторно.

**Вызов.** PlayerController по действию UI; тестовый Actor.

### BP_VT_GameSession.TryInviteVisitor

`VisitId: Name, ExpectedRevision: Integer → Validation`

Разрешить только первого доступного посетителя по QueueOrder; один активный визит.

**Вызов.** PlayerController по действию UI; тестовый Actor.

### BP_VT_GameSession.TryReadDialogueNode

`NodeId: Name, ExpectedRevision: Integer → Validation`

Записать чтение и OnReadGrants один раз.

**Вызов.** PlayerController по действию UI; тестовый Actor.

### BP_VT_GameSession.TryChooseDialogueOption

`OptionId: Name, ExpectedRevision: Integer → Validation`

Переход по существующему варианту текущего узла.

**Вызов.** PlayerController по действию UI; тестовый Actor.

### BP_VT_GameSession.TryInspect

`UVTRunSession::TryInspect(const FVTInspectionRequest& Request) → bool`

В рабочей сборке запрос содержит `VisitToken` и `ParameterId` из строки осмотра. Сессия сама находит симптом по состоянию и текущему расположению. Токен действует в пределах одного приёма. Повторный осмотр допустим, запрос от другого визита отклоняется.

Записать наблюдение; бесплатно.

**Вызов.** PlayerController по действию UI; тестовый Actor.

### BP_VT_GameSession.TrySetDraft

`NewDraft: ST_VT_ExperimentDraft, ExpectedRevision: Integer → Validation`

Сохранить выбор в памяти сессии; книга и осмотр не сбрасывают подготовку; огонь запускается отдельно как команда.

**Условия.** Неполный выбор допустим при подготовке. `ExpectedRevision` берётся из снимка, для которого игрок менял состав.

**Побочные эффекты.** Успешное изменение обновляет подготовку. Лечение начинается по команде «Применить». При устаревшей версии текущая подготовка сохраняется.

**Вызов.** PlayerController по действию UI; тестовый Actor.

### BP_VT_GameSession.TryGround

`ExpectedRevision: Integer → Validation`

Reception/Visit и лимит >0; расход 1 применения даже при Grace=0, снижение на 2 до минимума 0.

**Пример.** При нулевой Благодати и одном доступном применении успешное заземление оставляет Благодать равной нулю и расходует последнее применение.

**Вызов.** PlayerController по действию UI; тестовый Actor.

### BP_VT_GameSession.TryEndVisit

`ExpectedRevision: Integer → Validation`

Записать Completed/Released/Lost, очистить черновик. При завершении L3 один раз открыть Сурьму (Sb) и её начальную запись в книге до приглашения Миклаша.

**Вызов.** PlayerController по действию UI; тестовый Actor.

### BP_VT_GameSession.TryBeginDayEnd

`ExpectedRevision: Integer → Validation`

После завершения визита и обработки очереди дни 1 и 2 ведут в Offerings, день 3 — сразу в Ending.

**Если очередь ещё открыта.** Интерфейс запрашивает подтверждение пропуска. После `TrySkipRemainingVisits` получите актуальную ревизию для отдельного вызова `TryBeginDayEnd`.

**Вызов.** PlayerController по действию UI; тестовый Actor.

### BP_VT_GameSession.TrySkipRemainingVisits

`ExpectedRevision: Integer → Validation`

Явно отметить доступные визиты Skipped; вызывается подтверждением UI.

**Вызов.** PlayerController по действию UI; тестовый Actor.

### BP_VT_GameSession.TryBuyOffering

`OfferId: Name, ExpectedRevision: Integer → Validation`

Цена 2 Остатка. Повторные покупки разрешены. Купон на завтра либо случайное ещё не открытое Слово.

**Рабочая сборка.** `UVTRunSession::BeginOffering()` выдаёт снимок для одного переноса с идентификатором прохождения, новым RequestId и версией обмена. Версия меняется на входе в обмен, при успешной покупке и на выходе. `TryBuyOffering` возвращает `InvalidId` для повторно принятого запроса или чужого прохождения, `StaleRevision` для устаревшей версии и `WrongPhase` вне обмена. Отказ не меняет баланс, версию или награды.

**Отказы.** При недостатке Остатков вернуть `InsufficientResidue`. Если предложение недоступно, вернуть `OfferUnavailable`. Покупку и списание проводить вместе.

**Вызов.** PlayerController по действию UI; тестовый Actor.

### BP_VT_GameSession.TryFinishOfferings

`ExpectedRevision: Integer → Validation`

Только в дни 1 и 2 зафиксировать Кошмар по Благодати до сна. Остатки сохранить.

**Вызов.** PlayerController по действию UI; тестовый Actor.

### BP_VT_GameSession.TryCompleteNightmare

`ExpectedRevision: Integer → Validation`

Один раз Grace −4, следующий день; Nightmare → Reception.

**Вызов.** PlayerController по действию UI; тестовый Actor.

### BP_VT_GameSession.TryMarkBookRead

`EntryId: Name, SectionIds: Array<Name> → Validation`

Отметить только существующие открытые части.

**Вызов.** PlayerController по действию UI; тестовый Actor.

### BP_VT_GameSession.TryAcknowledgeNotification

`NotificationId: Guid → Validation`

Снять закладку по ID. При ручном закрытии не менять флаг чтения. При просмотре записи снять связанные с ней закладки.

**Вызов.** PlayerController по действию UI; тестовый Actor.

### BP_VT_GameSession.GrantBookSections

`Candidate: ST_VT_RunState, Grants: Array<ST_VT_BookGrant> → Updated: ST_VT_RunState` · Private

Идемпотентно дополнить книгу внутри общей операции.

### BP_VT_GameSession.CommitState

`Candidate: ST_VT_RunState, ExpectedRevision: Integer → Validation` · Private

Проверить инварианты, Revision+1, Set State, события.

**Вход.** `Candidate` — полностью подготовленная копия прохождения. `ExpectedRevision` указывает версию, на которой построена копия.

**При отказе.** При расхождении версий или нарушении инвариантов прежний `State` остаётся действующим. Вызывающая операция получает причину в `Validation`.

**Порядок.** После записи `State` подписчики могут читать новую ревизию. При выполнении опыта защита охватывает также регистрацию `RequestId` и отправку `OnExperimentCommitted`.

### BP_VT_GameSession.GrantExperimentKnowledge

`Candidate: ST_VT_RunState, Request: ST_VT_ExperimentRequest, Result: ST_VT_ExperimentResult → Updated: ST_VT_RunState` · Private

При реальном улучшении +1 каждому фактически полезному компоненту из UsefulSubstances; общие сведения доступны с момента открытия вещества, точные свойства открываются при третьем зачёте; свойства состава — по первому наблюдению.

### BP_VT_GameSession.ResetRun

`() → void`

Через CommitState перевести в пустое NotStarted, очистить ProcessedRequestIds. Уведомить контроллер о сбросе; старые открытия и уведомления не переносить.

**Вызов.** [[Классы/BP_VT_GameInstance#BP_VT_GameInstance.EndRun|BP_VT_GameInstance.EndRun]] / CreateNewRun.

### BP_VT_GameSession.TryExecuteExperiment

`Request: ST_VT_ExperimentRequest → Validation, Result: ST_VT_ExperimentResult`

Проверяет запрос, рассчитывает опыт и применяет результат одной операцией. Сессия проверяет ID готовой колбы, выбирает правило и фиксирует расход колбы с результатом.

**Условия вызова.** Контроллер передаёт один `RequestId` на нажатие. `RunId`, подготовка и `ExpectedRevision` относятся к одному снимку `PlayerView`.

**При успехе.** `Validation.bValid = true`. `Result` содержит исход принятого опыта, включая вредный исход. Изменения пациента, знания и расход колбы фиксируются вместе. Подписчики `OnStateCommitted` видят новое состояние, затем `OnExperimentCommitted` передаёт запись опыта.

**При отказе.** Проверяйте `Validation` перед использованием `Result`. Вложенное изменение получает `Busy`, устаревшая ревизия — `StaleRevision`, запрос прошлого прохождения или повтор принятого ID — `InvalidId`. Состав и ресурсы сохраняются.

**Пример.** Повторная передача принятого запроса после завершения вызова оставляет цену и число применений прежними. [[Разделы/14. Идентификаторы и защита от повторов|Порядок проверок]].

**Вызов.** PlayerController по действию UI; тестовый Actor.

## Делегаты и подписчики

### BP_VT_GameSession.OnStateCommitted

`OnStateCommitted(Revision: Integer)` · Event Dispatcher

**Условие отправки.** Всегда после полного Set State.

**Получатель.** BP_VT_PlayerController. HandleStateCommitted → GetPlayerView → Root.Render; без записи прохождения.

### BP_VT_GameSession.OnExperimentCommitted

`OnExperimentCommitted(Record: ST_VT_ExperimentRecord)` · Event Dispatcher

**Условие отправки.** После опыта; только сервисы/контроллер, не прямой WBP-доступ.

**Получатель.** BP_VT_PlayerController. HandleExperimentCommitted → BuildExperimentFeedback → Root.ShowFeedback.

### BP_VT_GameSession.OnBookChanged

`OnBookChanged(EntryIds: Array<Name>)` · Event Dispatcher

**Условие отправки.** После изменения/чтения книги.

**Получатель.** BP_VT_PlayerController. RefreshUI; обновить открытые/непрочитанные разделы.

### BP_VT_GameSession.OnNotificationQueued

`OnNotificationQueued(Notification: ST_VT_Notification)` · Event Dispatcher

**Условие отправки.** После открытия нового текста, один раз на новую выдачу.

**Получатель.** BP_VT_PlayerController через [[Классы/WBP_VT_Root|WBP_VT_Root]]. Добавить закладку в общий ряд без таймера.

### BP_VT_GameSession.OnEndingReached

`OnEndingReached(Ending: E_VT_Ending)` · Event Dispatcher

**Условие отправки.** При первом переходе в финал.

**Получатель.** BP_VT_PlayerController. OpenScreen(Ending); запретить лечебные действия.

## Связанные карточки

[[Классы/BP_VT_PlayerController|BP_VT_PlayerController]], [[Классы/BFL_VT_Alchemy|BFL_VT_Alchemy]], [[Классы/BFL_VT_Combinatorics|BFL_VT_Combinatorics]], [[Классы/BFL_VT_Treatment|BFL_VT_Treatment]], [[Классы/BFL_VT_RunRules|BFL_VT_RunRules]], [[Классы/BFL_VT_Presentation|BFL_VT_Presentation]].
