-- Run pg_partman maintenance hourly (creates future days, drops >3 days old)
SELECT cron.schedule(
    'partman-maintenance',
    '0 * * * *',
    $$CALL partman.run_maintenance_proc();$$
);
