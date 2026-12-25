-- Roll up yesterday's data every night at 00:01 UTC
SELECT cron.schedule(
    'rollup-daily-transactions',
    '01 0 * * *',
    $$
    INSERT INTO public.daily_summaries (user_id, summary_date, tx_count, total_amount)
    SELECT
        user_id,
        (CURRENT_DATE - INTERVAL '1 day')::date,
        COUNT(*),
        SUM(amount)
    FROM public.transactions
    WHERE created_at >= (CURRENT_DATE - INTERVAL '1 day')::timestamptz
      AND created_at <  CURRENT_DATE::timestamptz
      AND status = 'posted'
    GROUP BY user_id
    ON CONFLICT (user_id, summary_date) DO UPDATE
    SET
        tx_count     = EXCLUDED.tx_count,
        total_amount = EXCLUDED.total_amount;
    $$
);
