---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/book
  - system/ui
---

# BP_VT_Book

Открывает книгу из сцены с сохранением текущей подготовки опыта.

## Сценарий работы

[[03 Игровые системы#Core — исследование и лечение пациента|Core]] и [[03 Игровые системы#Meta — развитие прохождения|Meta]] · Чтение во время приёма помогает выбрать следующий опыт. Открытые статьи доступны и в последующих визитах.

Игрок нажимает на книгу в сцене. Контроллер вызывает Interact через общий интерфейс, а действие с видом Book открывает экран книги.

Текущая подготовка опыта сохраняется. Закрытие книги возвращает игрока к допустимому предыдущему экрану; сведения об открытых и прочитанных разделах ведёт сессия, а не Actor книги.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | [[Классы/BP_VT_Interactable\|BP_VT_Interactable]] |
| План размещения ассета | `Content/VT/Gameplay/Actors/BP_VT_Book.uasset` |
| Кто создаёт и хранит объект | Размещается на карте. ArchitectureTest — только карта проверки. |
| Жизненный цикл | Actor на карте. Наследует поля, GetInteractionInfo и SetInteractionFocus базы; не хранит копию лечения/Благодати. |
| Раздел | [[Разделы/09. Ввод, сцена и интерфейс\|Ввод, сцена и интерфейс]] |

Унаследованы из BP_VT_Interactable: SceneRoot, Mesh, InteractionKind, TargetId, bFocused, GetInteractionInfo и SetInteractionFocus. Interact переопределён. Собственных делегатов у базы нет.

## Методы и функции

### BP_VT_Book.Interact

`Controller: BP_VT_PlayerController → void` · Реализация [[Классы/BPI_VT_Interactable|BPI_VT_Interactable]]

Передаёт контроллеру действие Book. При открытии книги текущая подготовка опыта сохраняется.

## Связанные карточки

[[Классы/BP_VT_Interactable|BP_VT_Interactable]], [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]], [[Классы/WBP_VT_Book|WBP_VT_Book]], [[Классы/BP_VT_GameSession|BP_VT_GameSession]].
