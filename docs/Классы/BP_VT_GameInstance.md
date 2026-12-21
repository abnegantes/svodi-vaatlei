---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/framework
  - system/session
---

# BP_VT_GameInstance

**В рабочей лавке.** Назначен в Maps & Modes и создаётся движком. Подсистема UVTRunSession хранит ход игры. Каталог и загрузка настроек в разработке. [[Разделы/16. Рабочая сборка лавки|Рабочая сборка лавки]].

## Контракт полного демо

Создаёт каталог и игровую сессию, начинает прохождение и применяет настройки игрока.

## Сценарий работы

При запуске приложения Event Init вызывает InitializeServices: создаются каталог контента и игровая сессия, проверяются исходные данные. OnServicesReady сообщает контроллеру, можно ли подключать интерфейс.

Когда игрок выбирает новую игру, контроллер сбрасывает старое представление, а StartNewGame поручает Session.CreateNewRun создать новое состояние. ApplySettings сохраняет пользовательские настройки отдельно; EndRun завершает прохождение в памяти.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `GameInstance` |
| Ассет в проекте | `Content/VT/Framework/BP_VT_GameInstance.uasset` |
| Кто создаёт и хранит объект | Создаёт Unreal Engine; назначить в Project Settings. |
| Жизненный цикл | Одна на процесс игры; живёт при смене карт. Event Init вызывает InitializeServices. |
| Раздел | [[Разделы/03. Прохождение, дни и ресурсы\|Прохождение, дни и ресурсы]] |

Место в общей схеме: [[Разделы/01. Устройство проекта#Как связаны основные сущности|взаимодействия]], [[Разделы/01. Устройство проекта#Создание объектов и время жизни|создание и время жизни]].

## Собственные поля

### BP_VT_GameInstance.Session

`BP_VT_GameSession Object Reference` — Private; единственный владелец.

### BP_VT_GameInstance.Catalog

`BP_VT_ContentCatalog Object Reference` — Private; контент текущей сборки.

### BP_VT_GameInstance.Rules

`BP_VT_RulesProfile Object Reference` — Default DA_VT_Rules_DemoV1.

### BP_VT_GameInstance.Settings

[[Справочники/Структуры данных#ST_VT_Settings|ST_VT_Settings]] — Текущие настройки.

## Методы и функции

[[Классы/BP_VT_GameInstance#BP_VT_GameInstance.InitializeServices|InitializeServices]] · [[Классы/BP_VT_GameInstance#BP_VT_GameInstance.StartNewGame|StartNewGame]] · [[Классы/BP_VT_GameInstance#BP_VT_GameInstance.GetSession|GetSession]] · [[Классы/BP_VT_GameInstance#BP_VT_GameInstance.ApplySettings|ApplySettings]] · [[Классы/BP_VT_GameInstance#BP_VT_GameInstance.EndRun|EndRun]]

### BP_VT_GameInstance.InitializeServices

`() → Validation: ST_VT_ValidationResult`

Создать каталог и сессию, проверить контент.

**Вызов.** Event Init у GameInstance.

### BP_VT_GameInstance.StartNewGame

`() → Validation: ST_VT_ValidationResult`

PC сначала вызывает ResetPresentation; затем создать новый RunId и начальное состояние через Session.CreateNewRun. Открытия и ресурсы прошлого прохождения не переносить.

### BP_VT_GameInstance.GetSession

`() → Session: BP_VT_GameSession` · Pure

Служебный доступ для контроллера.

**Вызов.** [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]] при подключении к сервисам.

### BP_VT_GameInstance.ApplySettings

`NewSettings: ST_VT_Settings → void`

Применить звук/UI; записать отдельный слот настроек.

### BP_VT_GameInstance.EndRun

`() → void`

Завершить текущую сессию в памяти без записи прохождения; уведомить UI через Session.CommitState.

**Вызов.** [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.ReturnToMainMenu|BP_VT_PlayerController.ReturnToMainMenu]].

## Делегаты и подписчики

### BP_VT_GameInstance.OnServicesReady

`OnServicesReady(bSuccess: Boolean)` · Event Dispatcher

**Условие отправки.** После инициализации; PC также проверяет состояние при подключении.

**Получатель.** BP_VT_PlayerController. При успехе InitializeUI; при ошибке не запускать приём.

## Связанные карточки

[[Классы/BP_VT_GameSession|BP_VT_GameSession]], [[Классы/BP_VT_ContentCatalog|BP_VT_ContentCatalog]], [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]], [[Классы/BP_VT_SettingsSaveGame|BP_VT_SettingsSaveGame]].
