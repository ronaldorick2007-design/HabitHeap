const cron = require('node-cron');

function schedule(expression, task, options = {}) {
    if (!cron.validate(expression)) {
        throw new Error(`Invalid cron expression: ${expression}`);
    }

    return cron.schedule(expression, async () => {
        console.log(`Cron triggered: ${expression}`);

        try {
            await task();
        } catch (error) {
            console.error('Scheduled task failed:', error);
        }
    }, options);
}

module.exports = schedule;
