# Ключ YouTube для источника данных

Источник «YouTube» показывает на панели число подписчиков канала или зрителей трансляции. Портал берёт эти числа у YouTube Data API v3.

## Нужен ли свой ключ

Свой ключ необязателен. Без него портал получает данные общим ключом и обновляет их **раз в час**.

| | Без своего ключа | Со своим ключом |
|---|---|---|
| Подписчики канала | раз в час | раз в 5 минут |
| Зрители трансляции | раз в час | раз в минуту |

!!! tip "Ведёте трансляции — создайте свой ключ"
    Если на панели нужно следить за эфиром или другой активностью в реальном времени, например за числом зрителей во время стрима, создайте свой ключ. Без него число обновится только раз в час, и панель будет показывать устаревшее значение.

Для числа подписчиков общего ключа обычно достаточно.

## Что даёт ключ и чего не даёт

Ключ API не связан с вашим аккаунтом YouTube. Он принадлежит проекту в Google Cloud: по нему Google считает квоту запросов этого проекта.

С ключом без входа в аккаунт можно только читать **публичные данные** — то, что любой видит на YouTube без входа: число подписчиков, просмотры, названия видео. В документации YouTube: «unauthorized requests only retrieve public data» ([Getting started → Supported operations](https://developers.google.com/youtube/v3/getting-started)).

Ключ **не позволяет** управлять каналом: загружать, менять или удалять видео, писать комментарии, читать закрытые данные. Для этого нужен вход в аккаунт через OAuth 2.0 с вашим явным согласием на странице Google: «Operations that insert, update, or delete resources always require user authorization» ([Getting started](https://developers.google.com/youtube/v3/getting-started), [Authentication](https://developers.google.com/youtube/v3/guides/authentication)).

### Квота

- Проекту бесплатно выделяется **10 000 единиц в сутки** ([Getting started → Quota usage](https://developers.google.com/youtube/v3/getting-started)).
- Запрос числа подписчиков (`channels.list`) и зрителей трансляции (`videos.list`) стоит **1 единицу** ([Quota calculator](https://developers.google.com/youtube/v3/determine_quota_cost)).
- Со своим ключом портал тратит на один источник около 288 единиц в сутки на подписчиков (раз в 5 минут) или около 1 440 единиц на зрителей трансляции (раз в минуту). Квоты одного ключа хватает на трансляцию и несколько каналов.

### Если ключ попадёт к посторонним

Ключ с ограничением только на YouTube Data API v3 (шаг 5 ниже) подходит только для этого API. Посторонний сможет читать публичные данные YouTube и тратить квоту вашего проекта. Когда квота кончится, источник на панели перестанет обновляться до следующих суток.

Ключ без ограничений подходит ко всем API, включённым в проекте: «API keys without API restrictions can be used with all APIs that accept keys» ([Google Cloud: API keys](https://docs.cloud.google.com/docs/authentication/api-keys)). Поэтому ограничение обязательно.

Ключ можно в любой момент удалить или заменить новым на странице [Credentials](https://console.cloud.google.com/apis/credentials).

## Создание ключа

!!! note "Примечание"
    Ключ создаётся в отдельном проекте Google Cloud. Не берите ключи из проектов, где работают другие ваши сервисы, например Firebase: квота и ограничения у них общие.

### Шаг 1. Создайте проект

Откройте [создание проекта](https://console.cloud.google.com/projectcreate), впишите название в поле **Project name**, например `PIXEL`, и нажмите **Create**.

![Создание проекта](../img/youtube-01-project.png)

### Шаг 2. Включите YouTube Data API v3

Откройте [YouTube Data API v3](https://console.cloud.google.com/apis/library/youtube.googleapis.com) и нажмите **Enable**.

Ключ и API принадлежат проекту. Перед нажатием проверьте вверху страницы, рядом с логотипом Google Cloud, что выбран созданный проект. Проверяйте это и на следующих шагах.

![Включение YouTube Data API v3, вверху выбран проект PIXEL](../img/youtube-02-enable.png)

### Шаг 3. Откройте Credentials

В меню **APIs & Services** слева выберите **Credentials** или откройте [Credentials](https://console.cloud.google.com/apis/credentials) напрямую.

![Пункт Credentials в меню APIs & Services](../img/youtube-03-menu.png)

В новом проекте список **API Keys** пуст.

![Страница Credentials нового проекта](../img/youtube-04-credentials.png)

### Шаг 4. Создайте ключ

Нажмите **Create credentials** и выберите **API key**.

![Меню Create credentials](../img/youtube-05-create.png)

### Шаг 5. Ограничьте ключ при создании

В окне **Create API key**:

1. В поле **Name** впишите понятное название, например `PIXEL`.
2. Откройте список **Select API restrictions**, отметьте только **YouTube Data API v3** и нажмите **OK**. Чтобы быстрее найти пункт, начните вводить `YouTube` в строке **Filter**.
3. В разделе **Application restrictions** оставьте **None**: ключом пользуется сервер портала, а не сайт или приложение.
4. Нажмите **Create**.

![Окно Create API key: отмечен только YouTube Data API v3](../img/youtube-06-restrict.png)

### Шаг 6. Скопируйте ключ

В списке **API Keys** у ключа в столбце **Restrictions** должно быть указано **YouTube Data API v3**. Если там другое значение, нажмите на название ключа и исправьте ограничение.

![Ключ в списке API Keys](../img/youtube-07-list.png)

Нажмите **Show key** и скопируйте ключ кнопкой справа от него.

![Окно с ключом и кнопкой копирования](../img/youtube-08-show-key.png)

!!! warning "Осторожно"
    Не публикуйте ключ и не пересылайте его в переписке. Если ключ попал к посторонним, замените его на странице [Credentials](https://console.cloud.google.com/apis/credentials).

### Шаг 7. Вставьте ключ на портале

1. Откройте [Источники данных](https://portal.idryer.org/pixel/sources) и нажмите **«Новый источник»**.
2. Выберите тип источника **YouTube**, введите название, выберите, что показывать, и укажите канал.
3. Вставьте ключ в поле **«Свой ключ YouTube Data API v3 — необязательно»** и нажмите **«Сохранить»**.

На портале:

![Источник YouTube, поле своего ключа](../img/pixel-ui-source-youtube.png)

В приложении:

![Источник YouTube в приложении](../img/pixel-app-source-youtube.png){ width="320" }

Портал хранит ключ и больше его не показывает. Если ключ понадобится для другого источника, сохраните копию у себя.

Чтобы вернуться на общий ключ, откройте источник, отметьте **«Убрать свой ключ и перейти на общий»** и нажмите **«Сохранить»**.

## Как портал хранит ключ

- Ключ хранится в базе портала в зашифрованном виде. Без ключа шифрования, который есть только на сервере, прочитать его нельзя.
- Ключ не показывается в интерфейсе и не возвращается браузеру.
- В запросах к Google ключ передаётся заголовком `x-goog-api-key`, а не в адресе — так советует Google ([Best practices for managing API keys](https://docs.cloud.google.com/docs/authentication/api-keys-best-practices)).
