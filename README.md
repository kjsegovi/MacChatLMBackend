# MacChatLM

This is swift native application for MacOS and future IOS, to talk with multiple LLM providers.
The backend can be launched on your local hardware and access via the frontend desktop and mobile app.

The goal is the have the feature sets of apps such as Claude and ChatGPT. 

The backend also has routing and manual model selection capabilities. 
You should be able to use most OpenAI compatible endpoints.

I'll later create a getting started guide/wiki. For right now the plan is to have the stack
Backend (should become one container (docker/podman))
- Launch the api endpoint to communicate with the app 
- launch postgres to store chats across devices 
  - postgres will store chats, memories, and any embeddings
- Launch Firecrawl self hosting for web searching (should allow capability to add firecrawl api)
- It should handle all the llm calls, tool calls, routing, and db handling
- Maybe the models can be exposed via OpenAI comptible api as well? That way you can use the routing logic on other things like OpenCode and Zed. 

Frontend (should just be dmg installer)
- The idea is to have the same layout and feel as the ChatGPT app 
- The llms will be able to create memories from the conversations
- You will be able to use Apple's kits (possible integrate Siri, or any of the Apple foundation models)
- Can select any model or set to auto for choosing best model for the task 
