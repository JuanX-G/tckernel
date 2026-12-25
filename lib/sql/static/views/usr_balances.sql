CREATE VIEW public.v_user_balances AS
WITH cutoff AS (
    SELECT COALESCE(MAX(summary_date) + 1, '1970-01-01'::date) AS live_from
    FROM public.daily_summaries
)
SELECT
    user_id,
    SUM(amount) AS current_balance
FROM (
    SELECT user_id, total_amount AS amount
    FROM public.daily_summaries
    UNION ALL
    SELECT t.user_id, t.amount
    FROM public.transactions t
    CROSS JOIN cutoff c
    WHERE t.created_at >= c.live_from::timestamptz
) combined
GROUP BY user_id;
