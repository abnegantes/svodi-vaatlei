---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/ui
---

# BP_VT_CameraPawn

**В рабочей лавке.** Реализован в LavkaEye. SelectView(0) возвращает взгляд к прилавку. TurnView поворачивает голову, ToggleCrouch меняет высоту. Ходьба и смена ракурса по цифрам отключены. PickAt и PointerSample обслуживают выбор предметов. CloseInspection закрывает осмотр. RestoreRoomForNewRun восстанавливает обстановку при новом прохождении. Камера вычисляется в CalcCamera. Описанные ниже SetView и ViewAnchors для экранов пока не подключены. [[Разделы/16. Рабочая сборка лавки|Рабочая сборка лавки]].

## Контракт полного демо

Переключает камеру между ракурсами приёмной, стола и окна.

## Сценарий работы

Контроллер получает CameraPawn под управление и при смене основного экрана вызывает SetView. Pawn находит нужный Transform в ViewAnchors и перемещает камеру относительно SceneRoot.

Если для экрана нет отдельного ракурса, текущий вид сохраняется. Так открытие книги или паузы не требует нового положения камеры. Возможная анимация перехода относится к представлению.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `LavkaEye` → `Pawn` |
| Ассет в проекте | `Content/VT/Framework/BP_VT_CameraPawn.uasset` |
| Кто создаёт и хранит объект | Создаёт игровой фреймворк согласно настройкам GameMode и карты. |
| Жизненный цикл | Создаётся стандартным запуском игрока через GameMode у PlayerStart; PlayerController получает его под управление (Possess). Камера переключает ракурсы в пределах карты. |
| Раздел | [[Разделы/09. Ввод, сцена и интерфейс\|Ввод, сцена и интерфейс]] |

Место в общей схеме: [[Разделы/01. Устройство проекта#Как связаны основные сущности|взаимодействия]], [[Разделы/01. Устройство проекта#Создание объектов и время жизни|создание и время жизни]].

## Собственные поля

### BP_VT_CameraPawn.SceneRoot

`SceneComponent Object Reference` — Root.

### BP_VT_CameraPawn.Camera

`CameraComponent Object Reference` — Камера.

### BP_VT_CameraPawn.ViewAnchors

`Map<E_VT_Screen,Transform>` — Относительные Transform камеры к SceneRoot для ракурсов; задать в Class Defaults. Для Book/Pause сохранять предыдущий ракурс.

## Методы и функции

### BP_VT_CameraPawn.SetView

`Screen: E_VT_Screen → void` · Custom Event

Custom Event: найти ракурс Screen, применить Transform к Camera относительно SceneRoot; если записи нет (например Book/Pause), сохранить текущий ракурс. Анимация через Timeline при необходимости.

**Вызов.** [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]] после получения своего Pawn.

## Связанные карточки

[[Классы/BP_VT_GameMode|BP_VT_GameMode]], [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]].
