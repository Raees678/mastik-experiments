import subprocess
import re
import os

expected_nibbles = ['2', '7', '1', '1', '2', 'a', 'd', 'a', 'a', 'f', '1', '8', '0', 'c', '4', '3']
sample_sizes = [50000, 100000, 150000, 200000, 250000]

def run_test(samples):
    total_correct = 0
    
    for i in range(1, 101):
        result = subprocess.run(["../demo/ST-L1PP-AES", "-H", "-s", str(samples)], capture_output=True, text=True)
        output = result.stdout
        guesses = re.findall(r'Guess:([0-9a-f])-', output)
        # print(guesses)

        correct = 0
        for idx, guess in enumerate(guesses):
            if guess == expected_nibbles[idx]:
                correct += 1
        
        print(f"Run {i}: {correct}/16 nibbles correct")
        total_correct += correct
        
    
    return total_correct

def main():
    
    results = {}
    
    for samples in sample_sizes:
        print(f"Running test with {samples} samples")
        total_correct = run_test(samples)
        results[samples] = total_correct
        
        print("")
        print(f"Total correct: {total_correct} / {1600}")
        print(f"Average: {total_correct / 1600} / 16")
        print(f"Accuracy: {(total_correct * 100) / 1600}%")
        print("")
    
    # Final summary
    print("Final results:")
    for samples in sample_sizes:
        print(f"Samples: {samples}, Total correct: {results[samples]}, Average: {results[samples] / 1600}, Accuracy: {(results[samples] * 100) / 1600}%")

if __name__ == "__main__":
    main()

