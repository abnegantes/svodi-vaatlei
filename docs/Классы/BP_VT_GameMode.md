---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/framework
---

# BP_VT_GameMode

**В рабочей лавке.** Работает на L_VT_Workshop. В Class Defaults назначены BP_VT_PlayerController и BP_VT_CameraPawn, HUD стандартный. Проверка сервисов через HandleMatchReady относится к следующему этапу. [[Разделы/16. Рабочая сборка лавки|Рабочая сборка лавки]].

## Контракт полного демо

Назначает контроллер и камеру рабочей карты и проверяет готовность сервисов.

## Сценарий работы

При запуске рабочей карты движок использует назначенные классы контроллера и CameraPawn. В Event BeginPlay разработчик явно вызывает HandleMatchReady, чтобы проверить готовность GameInstance, Catalog и Session.

Само имя HandleMatchReady не создаёт автоматического события движка. Этот этап проверяет готовность сервисов; новое прохождение начинается отдельным действием из меню.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `LavkaMode` → `GameModeBase` |
| Ассет в проекте | `Content/VT/Framework/BP_VT_GameMode.uasset` |
| Кто создаёт и хранит объект | Создаёт игровой фреймворк согласно настройкам GameMode и карты. |
| Жизненный цикл | Движок создаёт при запуске карты; основной режим BP_VT_GameMode назначается в Maps & Modes, для L_VT_Workshop используется тот же режим. |
| Раздел | [[Разделы/11. Последовательность реализации в Unreal Engine\|Последовательность реализации в Unreal Engine]] |

Место в общей схеме: [[Разделы/01. Устройство проекта#Как связаны основные сущности|взаимодействия]], [[Разделы/01. Устройство проекта#Создание объектов и время жизни|создание и время жизни]].

Унаследованные Class Defaults: PlayerControllerClass = [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]]; DefaultPawnClass = [[Классы/BP_VT_CameraPawn|BP_VT_CameraPawn]]. Это настройки родителя GameModeBase, не собственные поля проекта. Стартовая карта задаётся в Maps & Modes.

## Методы и функции

### BP_VT_GameMode.HandleMatchReady

`() → void` · Custom Event

Custom Event проекта; явно вызвать из Event BeginPlay у GameMode. Проверить готовность GI/Catalog/Session; не запускать новую игру повторно. Это собственное событие, а не автоматическое событие готовности матча GameModeBase.

**Вызов.** Event BeginPlay этого BP_VT_GameMode (явная связь узлов).

## Связанные карточки

[[Классы/BP_VT_GameInstance|BP_VT_GameInstance]], [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]], [[Классы/BP_VT_CameraPawn|BP_VT_CameraPawn]].
