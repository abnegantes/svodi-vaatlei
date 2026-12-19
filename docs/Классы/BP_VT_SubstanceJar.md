---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/alchemy
---

# BP_VT_SubstanceJar

Позволяет выбрать вещество нажатием на его сосуд в сцене.

## Сценарий работы

[[03 Игровые системы#Core — исследование и лечение пациента|Core]] и [[03 Игровые системы#Meta — развитие прохождения|Meta]] · Сосуд участвует в приготовлении смеси, когда соответствующее вещество доступно в текущий день.

После обновления PlayerView контроллер вызывает SetAvailability: недоступный сосуд скрывается, доступный можно выбрать, уже выбранный получает отметку.

По клику Interact читает вещество из строки TargetId и вызывает Controller.SelectSubstance. Только после принятия изменения сессией обновляются сосуды и слоты атанора. Повторный клик по выбранному веществу не должен добавлять вторую копию.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | [[Классы/BP_VT_Interactable\|BP_VT_Interactable]] |
| План размещения ассета | `Content/VT/Gameplay/Actors/BP_VT_SubstanceJar.uasset` |
| Кто создаёт и хранит объект | Размещается на карте. ArchitectureTest — только карта проверки. |
| Жизненный цикл | Actor на карте. Наследует поля, GetInteractionInfo и SetInteractionFocus базы; не хранит копию лечения/Благодати. |
| Раздел | [[Разделы/05. Система приготовления смесей и проб\|Система приготовления смесей и проб]] |

Унаследованы из BP_VT_Interactable: SceneRoot, Mesh, InteractionKind, TargetId, bFocused, GetInteractionInfo и SetInteractionFocus. Interact переопределён. Собственных делегатов у базы нет.

## Методы и функции

### BP_VT_SubstanceJar.SetAvailability

`bAvailable: Boolean, bSelected: Boolean → void`

Только представление: скрыть недоступный сосуд, отключить collision и фокус; на выбранном оставить отметку, не расходовать запас.

**Вызов.** [[Классы/BP_VT_PlayerController#BP_VT_PlayerController.RefreshAlchemyWorld|BP_VT_PlayerController.RefreshAlchemyWorld]].

### BP_VT_SubstanceJar.Interact

`Controller: BP_VT_PlayerController → void` · Реализация [[Классы/BPI_VT_Interactable|BPI_VT_Interactable]]

Override; прочитать Substance из строки TargetId и вызвать Controller.SelectSubstance. Не перемещать Actor до принятия команды.

## Связанные карточки

[[Классы/BP_VT_Interactable|BP_VT_Interactable]], [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]], [[Классы/BP_VT_Athanor|BP_VT_Athanor]].
