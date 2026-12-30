# YouTube key for the data source

The YouTube source shows the number of channel subscribers or stream viewers on the panel. The portal takes these numbers from the YouTube Data API v3.

## Do you need your own key

Your own key is optional. Without it, the portal gets the data with a shared key and updates it **once an hour**.

| | Without your own key | With your own key |
|---|---|---|
| Channel subscribers | once an hour | every 5 minutes |
| Stream viewers | once an hour | once a minute |

!!! tip "If you stream, create your own key"
    If you want the panel to follow a stream or other live activity, such as the number of viewers, create your own key. Without it, the number updates only once an hour, and the panel will show an outdated value.

For the subscriber count, the shared key is usually enough.

## What the key gives and what it does not

An API key is not tied to your YouTube account. It belongs to a project in Google Cloud: Google uses it to count that project's request quota.

With a key and without signing in, you can only read **public data**, that is, what anyone sees on YouTube without signing in: subscriber count, views, video titles. From the YouTube documentation: “unauthorized requests only retrieve public data” ([Getting started → Supported operations](https://developers.google.com/youtube/v3/getting-started)).

The key does **not** let anyone manage the channel: upload, change or delete videos, write comments, or read private data. That requires signing in through OAuth 2.0 with your explicit consent on a Google page: “Operations that insert, update, or delete resources always require user authorization” ([Getting started](https://developers.google.com/youtube/v3/getting-started), [Authentication](https://developers.google.com/youtube/v3/guides/authentication)).

### Quota

- A project gets **10,000 units a day** for free ([Getting started → Quota usage](https://developers.google.com/youtube/v3/getting-started)).
- A request for the subscriber count (`channels.list`) or stream viewers (`videos.list`) costs **1 unit** ([Quota calculator](https://developers.google.com/youtube/v3/determine_quota_cost)).
- With your own key, the portal spends about 288 units a day per source on subscribers (every 5 minutes) or about 1,440 units on stream viewers (once a minute). The quota of one key is enough for a stream and several channels.

### If someone else gets the key

A key restricted to the YouTube Data API v3 (step 5 below) works only for that API. Someone else could read public YouTube data and spend your project's quota. When the quota runs out, the source on the panel stops updating until the next day.

A key without restrictions works with every API enabled in the project: “API keys without API restrictions can be used with all APIs that accept keys” ([Google Cloud: API keys](https://docs.cloud.google.com/docs/authentication/api-keys)). That is why the restriction is a must.

You can delete the key or replace it with a new one at any time on the [Credentials](https://console.cloud.google.com/apis/credentials) page.

## Creating the key

!!! note
    Create the key in a separate Google Cloud project. Do not take keys from projects that run your other services, such as Firebase: they share the quota and restrictions.

### Step 1. Create a project

Open [project creation](https://console.cloud.google.com/projectcreate), type a name in the **Project name** field, for example `PIXEL`, and press **Create**.

![Creating a project](../img/youtube-01-project.png)

### Step 2. Enable the YouTube Data API v3

Open [YouTube Data API v3](https://console.cloud.google.com/apis/library/youtube.googleapis.com) and press **Enable**.

The key and the API belong to a project. Before you press the button, check at the top of the page, next to the Google Cloud logo, that your new project is selected. Check this in the next steps too.

![Enabling the YouTube Data API v3, project PIXEL selected at the top](../img/youtube-02-enable.png)

### Step 3. Open Credentials

In the **APIs & Services** menu on the left, choose **Credentials**, or open [Credentials](https://console.cloud.google.com/apis/credentials) directly.

![Credentials item in the APIs & Services menu](../img/youtube-03-menu.png)

In a new project, the **API Keys** list is empty.

![Credentials page of a new project](../img/youtube-04-credentials.png)

### Step 4. Create the key

Press **Create credentials** and choose **API key**.

![Create credentials menu](../img/youtube-05-create.png)

### Step 5. Restrict the key as you create it

In the **Create API key** window:

1. In the **Name** field, type a clear name, for example `PIXEL`.
2. Open the **Select API restrictions** list, tick only **YouTube Data API v3** and press **OK**. To find the item faster, start typing `YouTube` in the **Filter** line.
3. Under **Application restrictions**, leave **None**: the key is used by the portal's server, not by a website or an app.
4. Press **Create**.

![Create API key window: only YouTube Data API v3 is ticked](../img/youtube-06-restrict.png)

### Step 6. Copy the key

In the **API Keys** list, the **Restrictions** column of your key must say **YouTube Data API v3**. If it says something else, press the key's name and correct the restriction.

![The key in the API Keys list](../img/youtube-07-list.png)

Press **Show key** and copy the key with the button to its right.

![Window with the key and the copy button](../img/youtube-08-show-key.png)

!!! warning
    Do not publish the key or send it in messages. If someone else gets it, replace it on the [Credentials](https://console.cloud.google.com/apis/credentials) page.

### Step 7. Paste the key on the portal

1. Open [Data sources](https://portal.idryer.org/pixel/sources) and press **New source**.
2. Choose the **YouTube** source type, enter a name, choose what to show and enter the channel.
3. Paste the key into the field **Your own YouTube Data API v3 key — optional** and press **Save**.

On the portal:

![YouTube source, field for your own key](../img/pixel-ui-source-youtube.png)

In the app:

![YouTube source in the app](../img/pixel-app-source-youtube.png){ width="320" }

The portal stores the key and never shows it again. If you will need it for another source, keep a copy.

To go back to the shared key, open the source, tick **Remove your key and use the shared one** and press **Save**.

## How the portal stores the key

- The key is stored encrypted in the portal's database. It cannot be read without the encryption key, which exists only on the server.
- The key is not shown in the interface and is not sent back to the browser.
- In requests to Google, the key is sent in the `x-goog-api-key` header, not in the address, as Google recommends ([Best practices for managing API keys](https://docs.cloud.google.com/docs/authentication/api-keys-best-practices)).
