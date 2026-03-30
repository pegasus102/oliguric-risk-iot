import pandas as pd
import numpy as np

def make_fake_clinical_data(num_samples=5000):
    """
    Simulating the IoT data stream: BPM, Temp, and Flow Rate.
    Adding 'delta_t' to mimic the 30-second ThingSpeak delay and network jitter.
    """
    np.random.seed(42)
    
    # Building a basic dataset that looks like my sensor outputs
    data = {
        'timestamp': pd.date_range(start='2026-01-01', periods=num_samples, freq='15T'),
        'bpm': np.random.normal(75, 15, num_samples),        # Pulse sensor values
        'temp': np.random.normal(37, 1.2, num_samples),      # DHT11 values
        'flow_rate': np.random.uniform(0.1, 2.0, num_samples), # Water flow sensor (ml/hr)
        'delta_t': np.random.uniform(20, 60, num_samples)    # Random delays in seconds
    }
    
    df = pd.DataFrame(data)
    
    # Defining 'Risk' based on basic medical logic: 
    # if urine flow is low and temp is high, risk goes up.
    df['target'] = ((df['flow_rate'] < 0.4) & (df['temp'] > 38.0)).astype(int)
    
    return df

if __name__ == "__main__":
    # Just running this once to get a CSV for the repo
    df = make_fake_clinical_data()
    df.to_csv('oliguric_data_simulated.csv', index=False)
    print("CSV created. Ready for training.")