WITH cancelled AS (
    UPDATE public.contracts
    SET status = 'cancelled',
        updated_at = now()
    WHERE id = $1::BIGINT
      AND status = 'open'
    RETURNING id, holder_id, notional_amount
)
INSERT INTO public.transactions (
    idempotency_key, user_id, contract_id, entry_type, amount, status, memo
)
SELECT
    'cancel-contract-' || id,
    holder_id,
    id,
    'reversal',
    notional_amount,
    'posted',
    'Voided forward contract purchase'
FROM cancelled;
