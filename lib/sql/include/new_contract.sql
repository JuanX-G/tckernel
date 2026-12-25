WITH new_contract AS (
    INSERT INTO public.contracts (holder_id, instrument, side, units, price, settlement_date)
    VALUES ($1::BIGINT, $2::TEXT, $3::TEXT, $4::BIGINT, $5::BIGINT, $6::DATE)
    RETURNING id, holder_id, notional_amount
)
INSERT INTO public.transactions (
    idempotency_key, user_id, contract_id, entry_type, amount, status, memo
)
SELECT
    'open-contract-' || id,
    holder_id,
    id,
    'contract_open',
    -notional_amount,
    'posted',
    'Initial forward contract purchase'
FROM new_contract;
