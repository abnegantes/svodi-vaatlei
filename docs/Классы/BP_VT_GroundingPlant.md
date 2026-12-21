---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/ui
---

# BP_VT_GroundingPlant

**В рабочей лавке.** В сцене используется SM_VT_24_Vine с тегом LV_Vine. UVTRunSession.TryGround проверяет лимит и снимает 2 Благодати до минимума 0. Листья реагируют только на разрешённое касание. [[Разделы/16. Рабочая сборка лавки|Рабочая сборка лавки]].

## Контракт полного демо

Передаёт запрос на заземление при взаимодействии игрока с вьюнком.

## Сценарий работы

[[03 Игровые системы#Core — исследование и лечение пациента|Core]] и [[03 Игровые системы#Meta — развитие прохождения|Meta]] · Заземление снижает Благодать во время работы и расходует одно из применений на день.

Игрок нажимает на вьюнок, когда доступно заземление. Взаимодействие с видом Grounding передаётся через контроллер к Session.TryGround, где повторно проверяются условия.

Сессия изменяет Благодать и расходует применение по правилам. Даже при нулевой Благодати применение расходуется. Actor отвечает за взаимодействие в сцене; отдельной копии ресурса у него нет.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | [[Классы/BP_VT_Interactable\|BP_VT_Interactable]] |
| План размещения ассета | `Content/VT/Gameplay/Actors/BP_VT_GroundingPlant.uasset` |
| Кто создаёт и хранит объект | Размещается на карте. ArchitectureTest — только карта проверки. |
| Жизненный цикл | Actor на карте. Наследует поля, GetInteractionInfo и SetInteractionFocus базы; не хранит копию лечения/Благодати. |
| Раздел | [[Разделы/09. Ввод, сцена и интерфейс\|Ввод, сцена и интерфейс]] |

Унаследованы из BP_VT_Interactable: SceneRoot, Mesh, InteractionKind, TargetId, bFocused, GetInteractionInfo и SetInteractionFocus. Interact переопределён. Собственных делегатов у базы нет.

## Методы и функции

### BP_VT_GroundingPlant.Interact

`Controller: BP_VT_PlayerController → void` · Реализация [[Классы/BPI_VT_Interactable|BPI_VT_Interactable]]

Передаёт действие Grounding контроллеру. Условия и расход применения проверяет игровая сессия.

## Связанные карточки

[[Классы/BP_VT_Interactable|BP_VT_Interactable]], [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]], [[Классы/BP_VT_GameSession|BP_VT_GameSession]].
