import asyncio
import time
import random

# --- Utilities ---

async def simulated_network_request(request_id):
    """
    Simulates an IO-bound operation (e.g., fetching data from a URL).
    This releases the GIL (during sleep), allowing other tasks to run.
    """
    # Simulate network latency between 100ms and 500ms
    latency = random.uniform(0.1, 0.5)
    await asyncio.sleep(latency)
    return f"Response_{request_id}", latency

# --- Pipeline Stages ---

async def fetch_stage(queue_in, queue_out):
    """
    Producer: Generates requests and fetches data.
    """
    for i in range(10): # Process 10 items
        # Simulate generating a request
        print(f"[Fetch] Initiating Request {i}...")
        
        # Async IO operation
        data, latency = await simulated_network_request(i)
        
        item = {'id': i, 'data': data, 'fetch_time': latency}
        await queue_out.put(item)
        
        # Simulate some throttle or pace
        await asyncio.sleep(0.05)
    
    # Signal done
    await queue_out.put(None)
    print("[Fetch] Done.")

async def process_stage(queue_in, queue_out):
    """
    Transformer: Processes data.
    Even though this might be CPU bound, in an async pipeline it should ideally be
    non-blocking or offloaded to an executor if heavy. Here we assume it's swift
    or also involves IO (like writing to a db).
    """
    while True:
        item = await queue_in.get()
        if item is None:
            # Propagate termination
            await queue_out.put(None)
            queue_in.task_done()
            break
            
        # Simulate processing - async sleep represents 'waiting for DB write'
        # If this was CPU bound, we would block the event loop!
        # Correct way for heavy CPU: await loop.run_in_executor(None, heavy_func, ...)
        
        # Simulating IO-bound processing (e.g. database query)
        await asyncio.sleep(0.2) 
        
        item['processed'] = True
        await queue_out.put(item)
        queue_in.task_done()
        
    print("[Process] Done.")

async def output_stage(queue_in):
    """
    Consumer: Logs results.
    """
    while True:
        item = await queue_in.get()
        if item is None:
            queue_in.task_done()
            break
        
        print(f"[Output] Finished Item {item['id']} | "
              f"Fetch Latency: {item['fetch_time']:.2f}s")
        queue_in.task_done()
        
    print("[Output] Done.")

async def main():
    print("Starting AsyncIO Pipeline (IO-Bound Showcase)...")
    print("------------------------------------------------")
    
    # Queues connect the stages "softly"
    q1 = asyncio.Queue(maxsize=5)
    q2 = asyncio.Queue(maxsize=5)
    
    # Start all stages concurrently
    start_time = time.time()
    
    # We use gather to run them all
    await asyncio.gather(
        fetch_stage(None, q1),
        process_stage(q1, q2),
        output_stage(q2)
    )
    
    total_time = time.time() - start_time
    print(f"\nTotal Pipeline Time: {total_time:.2f}s")
    print("Notice that total time is much less than the sum of all sleep times due to concurrency.")

if __name__ == "__main__":
    asyncio.run(main())
