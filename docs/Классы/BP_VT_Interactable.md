---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/ui
---

# BP_VT_Interactable

**В рабочей лавке.** Пока действия реквизита определяют теги Actor и обработчик LavkaEye. Следующие поля относятся к игровым объектам, которые будут передавать команды сессии. [[Разделы/16. Рабочая сборка лавки|Рабочая сборка лавки]].

## Контракт полного демо

Предоставляет объектам сцены общие компоненты и обработку наведения.

## Сценарий работы

При наведении контроллер запрашивает сведения через [[Классы/BPI_VT_Interactable|BPI_VT_Interactable]] и включает визуальное выделение. Базовый класс предоставляет общий корень сцены, Mesh, идентификатор цели и признак фокуса.

При клике вызывается Interact. Дочерний класс переопределяет действие для своего предмета; общие GetInteractionInfo и SetInteractionFocus наследуются. Изменяемое лечение и Благодать остаются в сессии.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `Actor + BPI_VT_Interactable` |
| План размещения ассета | `Content/VT/Gameplay/Actors/BP_VT_Interactable.uasset` |
| Кто создаёт и хранит объект | Размещается на карте. ArchitectureTest — только карта проверки. |
| Жизненный цикл | Определяется владельцем экземпляра. |
| Раздел | [[Разделы/09. Ввод, сцена и интерфейс\|Ввод, сцена и интерфейс]] |

Место в общей схеме: [[Разделы/01. Устройство проекта#Как связаны основные сущности|взаимодействия]], [[Разделы/01. Устройство проекта#Создание объектов и время жизни|создание и время жизни]].

Actor — родитель; BPI_VT_Interactable — реализуемый интерфейс, а не второй родитель.

## Собственные поля

### BP_VT_Interactable.SceneRoot

`SceneComponent Object Reference` — Root.

### BP_VT_Interactable.Mesh

`StaticMeshComponent Object Reference` — Вид объекта.

### BP_VT_Interactable.InteractionKind

[[Справочники/Перечисления|E_VT_InteractionKind]] — Назначение.

### BP_VT_Interactable.TargetId

`Name` — ID связанной сущности.

### BP_VT_Interactable.bFocused

`Boolean` — Только визуальный фокус.

## Методы и функции

### BP_VT_Interactable.GetInteractionInfo

`Controller: BP_VT_PlayerController → Info: ST_VT_InteractionInfo` · Реализация BPI_VT_Interactable

Реализация BPI; читать разрешённые данные.

### BP_VT_Interactable.SetInteractionFocus

`bFocused: Boolean → void` · Реализация BPI_VT_Interactable

Реализация BPI; материал/outline/маркер.

### BP_VT_Interactable.Interact

`Controller: BP_VT_PlayerController → void` · Реализация BPI_VT_Interactable

Базовая реализация; дочерний класс переопределяет.

## Связанные карточки

[[Классы/BPI_VT_Interactable|BPI_VT_Interactable]], [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]], [[Классы/BP_VT_Athanor|BP_VT_Athanor]], [[Классы/BP_VT_SubstanceJar|BP_VT_SubstanceJar]].
