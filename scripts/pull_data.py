import yfinance as yf
import pandas as pd
import os

TICKER  = "AAPL"   # change to whatever underlying you want
OUTPUT  = os.path.join(os.path.dirname(__file__), "../data/raw/aapl_options.csv")

def pull(ticker_symbol: str, output_path: str) -> None:
    ticker  = yf.Ticker(ticker_symbol)
    info    = ticker.info
    spot    = info.get("regularMarketPrice") or info.get("previousClose")
    print(f"{ticker_symbol} spot: {spot}")

    expiries = ticker.options
    print(f"Found {len(expiries)} expiries: {expiries}")

    rows = []
    for expiry in expiries:
        chain = ticker.option_chain(expiry)
        for df, opt_type in [(chain.calls, "call"), (chain.puts, "put")]:
            df = df.copy()
            df["ticker"] = ticker_symbol
            df["optionType"] = opt_type
            df["expiry"]     = expiry
            rows.append(df)

    combined = pd.concat(rows, ignore_index=True)

    # Keep only the columns your C++ parser expects
    combined = combined[[
        "ticker","expiry", "optionType", "strike",
        "bid", "ask", "lastPrice",
        "volume", "openInterest"
    ]].copy()

    combined["mid"] = (combined["bid"] + combined["ask"]) / 2.0

    os.makedirs(os.path.dirname(output_path), exist_ok=True)
    combined.to_csv(output_path, index=False)
    print(f"Saved {len(combined)} rows to {output_path}")
    spot_path=os.path.join(os.path.dirname(output_path), "spot.txt")
    with open(spot_path,"w") as f:
        f.write(str(spot))
    print(f"Spot price {spot} saved to {spot_path}")
    
    



if __name__ == "__main__":
    pull(TICKER, OUTPUT)