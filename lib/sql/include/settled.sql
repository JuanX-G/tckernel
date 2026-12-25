WITH settled AS (
    UPDATE public.contracts
    SET status = 'settled',
        updated_at = now()
    WHERE id = $1::BIGINT
      AND status = 'open'
    RETURNING id, holder_id, notional_amount
)
INSERT INTO public.transactions (
    idempotency_key, user_id, contract_id, entry_type, amount, status, memo
)
SELECT
    'settle-contract-' || id,
    holder_id,
    id,
    'settlement',
    notional_amount + $2::BIGINT,
    'posted',
    'Contract settled at maturity'
FROM settled;
