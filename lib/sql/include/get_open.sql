SELECT
    instrument,
    side,
    SUM(units)           AS total_units,
    SUM(notional_amount) AS total_exposure
FROM public.contracts
WHERE holder_id = $1::BIGINT
  AND status = 'open'
GROUP BY instrument, side;
