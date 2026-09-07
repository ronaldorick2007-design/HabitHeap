async function getOpenRouterResponse(prompt) {
    const apiKey = process.env.OPENROUTER_API_KEY;

    if (!apiKey) {
        throw new Error('OPENROUTER_API_KEY is missing');
    }

    const response = await fetch(
        'https://openrouter.ai/api/v1/chat/completions',
        {
            method: 'POST',
            headers: {
                'Authorization': `Bearer ${apiKey}`,
                'Content-Type': 'application/json',
                'HTTP-Referer': 'https://tech-news-openrouter.onrender.com',
                'X-Title': 'Tech News JARVIS'
            },
            body: JSON.stringify({
                model: 'openrouter/free',
                messages: [
                    {
                        role: 'system',
                        content: 'You are JARVIS, a sophisticated personal technology news assistant.'
                    },
                    {
                        role: 'user',
                        content: prompt
                    }
                ],
                temperature: 0.7
            })
        }
    );

    if (!response.ok) {
        const body = await response.text();
        throw new Error(`OpenRouter HTTP ${response.status}: ${body}`);
    }

    const data = await response.json();

    const text = data.choices?.[0]?.message?.content?.trim();

    if (!text) {
        throw new Error('OpenRouter returned an empty response');
    }

    return text;
}

module.exports = getOpenRouterResponse;
